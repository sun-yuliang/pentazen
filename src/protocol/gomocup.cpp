#include "protocol/gomocup.h"

#include "search/worker_pool.h"

#include <bitset>
#include <cctype>
#include <iomanip>
#include <iostream>
#include <optional>
#include <sstream>
#include <string>

namespace PentaZen {
namespace {

std::string keyword(std::istream& line) {
    std::string name;
    line >> name;
    for (char& c : name)
        c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    return name;
}

bool finished(std::istream& line) {
    line >> std::ws;
    return line.eof();
}

std::optional<Move> coordinate(std::istream& line) {
    char comma;
    int  x, y;
    // Validate before packing. An out-of-range coordinate can otherwise
    // carry into the next row and appear to be a valid square.
    if (!(line >> x >> comma >> y) || comma != ',' || x < 0 || x >= BOARD_SIDE || y < 0
        || y >= BOARD_SIDE)
        return std::nullopt;
    return make_move(x, y);
}

// Consume the complete payload even on errors. Only commit a new position
// after checking ownership, counts and duplicates, so a bad BOARD is atomic.
std::optional<std::vector<Move>> read_board(std::istream& in, bool swap, bool analysis) {
    std::array<std::vector<Move>, 2> sides;
    std::bitset<MOVE_CAPACITY>       seen;
    bool                             valid = true;
    std::string                      text;
    while (std::getline(in, text))
    {
        std::istringstream line(text);
        std::istringstream command(text);
        if (keyword(command) == "DONE")
        {
            if (!valid || !finished(command))
                return std::nullopt;
            if (swap)
            {
                const auto n = sides[0].size();
                if (BOARD_SIDE == 20 || (n != 0 && n != 3 && n != 5))
                    return std::nullopt;
                return sides[0];
            }
            // Gomocup labels stones relative to the engine. A normal BOARD
            // requests our move, so the opponent may have one extra stone.
            const auto ours   = sides[0].size();
            const auto theirs = sides[1].size();
            if (theirs > ours + 1 || ours > theirs + size_t(analysis))
                return std::nullopt;
            size_t            first = theirs > ours ? 1 : 0;
            std::vector<Move> moves;
            for (size_t i = 0; i < ours + theirs; ++i)
                moves.push_back(sides[(first + i) % 2][i / 2]);
            return moves;
        }
        auto m     = coordinate(line);
        int  owner = 1;
        char comma;
        if (!m || seen[*m]
            || (!swap && (!(line >> comma >> owner) || comma != ',' || (owner != 1 && owner != 2)))
            || !finished(line))
        {
            valid = false;
            continue;
        }
        seen.set(*m);
        sides[owner - 1].push_back(*m);
    }
    return std::nullopt;
}

void print_report(std::ostream& out, const SearchReport& report, bool analysis, bool experimental) {
    const auto& result = report.result;
    if (analysis)
        out << "MESSAGE REALTIME BEST " << rank_of(result.pv[0]) << ',' << file_of(result.pv[0])
            << '\n';
    out << "MESSAGE dep " << result.depth << '-' << report.maxPly << " ev ";
    if (result.score > SCORE_WIN_THRESHOLD)
        out << "+v" << SCORE_WIN - result.score;
    else if (result.score < -SCORE_WIN_THRESHOLD)
        out << "-v" << SCORE_WIN + result.score;
    else
        out << result.score;
    const auto elapsed = std::max<Millis>(1, report.elapsed);
    out << " nd " << report.nodes << " tm " << elapsed << " sp " << report.nodes / elapsed;
    if (analysis || experimental)
    {
        out << " pv";
        for (Move m : result.pv)
        {
            if (!m)
                break;
            out << ' ' << m;
        }
    }
    out << std::endl;
}

void configure(WorkerPool& pool, std::istream& line, std::ostream& out) {
    auto name = keyword(line);
    // Ignore optional metadata such as INFO folder, including spaces in paths.
    if (name != "RULE" && name != "THREAD_NUM" && name != "HASH_SIZE" && name != "TIMEOUT_TURN"
        && name != "TIMEOUT_MATCH" && name != "TIME_LEFT")
        return;
    Millis value;
    if (!(line >> value) || !finished(line) || value < 0 || value > 2147483647)
    {
        out << "ERROR invalid INFO value" << std::endl;
        return;
    }
    if (name == "RULE")
    {
        if (value == 0)
            pool.set_rule(FREESTYLE);
        else if (BOARD_SIDE == 15 && (value == 1 || value == 2 || value == 4))
            pool.set_rule(value == 1 ? STANDARD : RENJU);
        else
            out << "ERROR unsupported rule" << std::endl;
    }
    else if (name == "THREAD_NUM")
    {
        if (value >= 1 && value <= 32)
            pool.resize(size_t(value));
        else
            out << "ERROR invalid thread count" << std::endl;
    }
    else if (name == "HASH_SIZE")
    {
        if (value >= 1024 && value <= 4096 * 1024)
            pool.resize_hash(size_t(value / 1024));
        else
            out << "ERROR invalid hash size" << std::endl;
    }
    else if (name == "TIMEOUT_TURN")
        pool.limits.turn = value ? value : 2147483647;
    else if (name == "TIMEOUT_MATCH")
        pool.limits.match = value ? value : 2147483647;
    else
        pool.limits.remaining = value;
}

void forbidden_points(Board& board, std::ostream& out) {
    out << "FORBID " << std::setfill('0');
    for (Move m = MOVE_NONE; m != MOVE_CAPACITY; ++m)
        if (board.is_empty(m) && board.is_foul(m))
            out << std::setw(2) << rank_of(m) << std::setw(2) << file_of(m);
    out << std::setfill(' ') << '.' << std::endl;
}

}  // namespace

void run_protocol(std::istream& input, std::ostream& out) {
    WorkerPool pool;
    pool.onIteration = [&](const SearchReport& report) {
        print_report(out, report, pool.analysis, pool.experimental);
    };
    pool.onMove = [&](Move m) {
        if (m == MOVE_NONE)
            out << "SWAP" << std::endl;
        else
            out << rank_of(m) << ',' << file_of(m) << std::endl;
    };
    auto request = [&](bool swap = false) {
        if (pool.board().outcome() == PIECE_NONE)
            pool.start(swap);
        else
            out << "ERROR game already over" << std::endl;
    };

    out << "MESSAGE PentaZen " PENTAZEN_VERSION " by Sun Yuliang" << std::endl;
    std::string text;
    while (std::getline(input, text))
    {
        std::istringstream line(text);
        const auto         cmd = keyword(line);
        if (cmd.empty())
            continue;
        pool.stop();
        auto& board = pool.board();
        if (cmd == "END")
            break;
        if (cmd == "ABOUT")
            out << "name=\"PentaZen\", version=\"" PENTAZEN_VERSION
                   "\", author=\"Sun Yuliang\", country=\"China\""
                << std::endl;
        else if (cmd == "START" || cmd == "RESTART")
        {
            int size;
            if (cmd == "START" && (!(line >> size) || size != BOARD_SIDE || !finished(line)))
                out << "ERROR unsupported size" << std::endl;
            else
            {
                pool.reset();
                out << "OK" << std::endl;
            }
        }
        else if (cmd == "RECTSTART")
            out << "ERROR unsupported size" << std::endl;
        else if (cmd == "BEGIN")
            request();
        else if (cmd == "TURN")
        {
            auto m = coordinate(line);
            if (!m || !finished(line) || !board.is_empty(*m) || board.outcome() != PIECE_NONE)
                out << "ERROR invalid move" << std::endl;
            else
            {
                pool.play(*m);
                request();
            }
        }
        else if (cmd == "TAKEBACK")
        {
            bool valid = !board.is_empty();
            if (!finished(line))
            {
                auto m = coordinate(line);
                valid  = valid && m && finished(line) && *m == board.last_move(1);
            }
            if (!valid)
                out << "ERROR invalid takeback" << std::endl;
            else
            {
                pool.undo();
                out << "OK" << std::endl;
            }
        }
        else if (cmd == "BOARD" || cmd == "YXBOARD" || cmd == "SWAP2BOARD")
        {
            const bool swap  = cmd == "SWAP2BOARD";
            const auto moves = read_board(input, swap, cmd == "YXBOARD");
            if (!moves)
            {
                out << "ERROR invalid board" << std::endl;
                continue;
            }
            pool.reset();
            if (swap)
            {
                pool.set_rule(STANDARD);
                pool.experimental = true;
            }
            for (Move m : *moves)
                pool.play(m);
            if (swap && moves->empty())
            {
                for (auto m : {make_move(7, 7), make_move(6, 8), make_move(9, 5)})
                    pool.play(m);
                out << "7,7 6,8 9,5" << std::endl;
            }
            else if (cmd != "YXBOARD")
                request(swap);
        }
        else if (cmd == "INFO")
            configure(pool, line, out);
        else if (cmd == "YXHASHCLEAR")
            pool.clear_history();
        else if (cmd == "YXSHOWFORBID" && board.rule() == RENJU)
            forbidden_points(board, out);
        else if (cmd == "YXSHOWINFO")
        {
            pool.analysis = true;
            out << "MESSAGE INFO MAX_HASH_SIZE 22\nMESSAGE INFO MAX_THREAD_NUM 32" << std::endl;
        }
        else
            out << "UNKNOWN" << std::endl;
    }
    pool.stop();
}

}  // namespace PentaZen
