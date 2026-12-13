#include "protocol/gomocup.h"

#include "game/geometry.h"
#include "protocol/input.h"
#include "protocol/search_output.h"
#include "search/worker_pool.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <iomanip>
#include <istream>
#include <optional>
#include <ostream>
#include <sstream>
#include <string>
#include <string_view>

namespace PentaZen {
namespace {

using Protocol::BoardMode;
using Protocol::coordinate;
using Protocol::finished;
using Protocol::keyword;

constexpr std::array SWAP_OPENING{Move{7, 7}, Move{6, 8}, Move{9, 5}};
constexpr Millis     KIB_PER_MIB = 1024;

std::optional<Rule> parse_rule(std::int64_t value) noexcept {
    switch (value)
    {
        case 0:
            return Rule::Freestyle;
        case 1:
            return Rule::Standard;
        case 2:  // Legacy Renju code.
        case 4:
            return Rule::Renju;
        default:
            return std::nullopt;
    }
}

class Session {
public:
    Session(std::istream& input, std::ostream& output) :
        input_(input),
        out_(output) {
        pool_.onIteration = [this](const SearchReport& report) {
            Protocol::print_report(out_, report, pool_.analysis, pool_.experimental);
        };
        pool_.onMove = [this](Move move) {
            Protocol::print_move(out_, move);
        };
    }

    void run();

private:
    void dispatch(std::string_view command, std::istream& line);
    void request_move(bool swap = false);
    void turn(std::istream& line);
    void takeback(std::istream& line);
    void load_board(BoardMode mode);
    void configure(std::istream& line);
    void show_forbidden();

    std::istream& input_;
    std::ostream& out_;
    WorkerPool    pool_;
};

void Session::request_move(bool swap) {
    if (pool_.board().outcome() == Outcome::Ongoing)
        pool_.start(swap);
    else
        out_ << "ERROR game already over" << std::endl;
}

void Session::turn(std::istream& line) {
    const auto  move  = coordinate(line);
    const auto& board = pool_.board();
    if (!move || !finished(line) || !board.is_empty(*move) || board.outcome() != Outcome::Ongoing)
    {
        out_ << "ERROR invalid move" << std::endl;
        return;
    }
    pool_.play(*move);
    request_move();
}

void Session::takeback(std::istream& line) {
    const auto& board = pool_.board();
    bool        valid = !board.is_empty();
    if (!finished(line))
    {
        const auto move = coordinate(line);
        valid           = valid && move && finished(line) && *move == board.last_move();
    }
    if (!valid)
    {
        out_ << "ERROR invalid takeback" << std::endl;
        return;
    }
    pool_.undo();
    out_ << "OK" << std::endl;
}

void Session::load_board(BoardMode mode) {
    const auto moves = Protocol::read_board(input_, mode);
    if (!moves)
    {
        out_ << "ERROR invalid board" << std::endl;
        return;
    }

    const bool swap = mode == BoardMode::Swap2;
    pool_.reset();
    if (swap)
    {
        pool_.set_rule(Rule::Standard);
        pool_.experimental = true;
    }
    for (const Move move : *moves)
        pool_.play(move);
    if (swap && moves->empty())
    {
        for (const Move move : SWAP_OPENING)
            pool_.play(move);
        out_ << "7,7 6,8 9,5" << std::endl;
    }
    else if (mode != BoardMode::Analysis)
        request_move(swap);
}

void Session::configure(std::istream& line) {
    const auto name = keyword(line);
    // Ignore optional metadata, including paths with spaces.
    if (name != "RULE" && name != "THREAD_NUM" && name != "HASH_SIZE" && name != "TIMEOUT_TURN"
        && name != "TIMEOUT_MATCH" && name != "TIME_LEFT")
        return;
    std::int64_t value;
    if (!(line >> value) || !finished(line) || value < 0 || value > UNLIMITED_TIME)
    {
        out_ << "ERROR invalid INFO value" << std::endl;
        return;
    }
    if (name == "RULE")
    {
        const auto rule = parse_rule(value);
        if (rule && supported(*rule))
            pool_.set_rule(*rule);
        else
            out_ << "ERROR unsupported rule" << std::endl;
    }
    else if (name == "THREAD_NUM")
    {
        if (value >= 1 && value <= static_cast<Millis>(WorkerPool::MAX_THREADS))
            pool_.resize(static_cast<std::size_t>(value));
        else
            out_ << "ERROR invalid thread count" << std::endl;
    }
    else if (name == "HASH_SIZE")
    {
        constexpr Millis MAX_KIB = TranspositionTable::MAX_MIB * KIB_PER_MIB;
        if (value >= KIB_PER_MIB && value <= MAX_KIB)
            pool_.resize_hash(static_cast<std::size_t>(value / KIB_PER_MIB));
        else
            out_ << "ERROR invalid hash size" << std::endl;
    }
    else if (name == "TIMEOUT_TURN")
        pool_.limits.turn = value ? value : UNLIMITED_TIME;
    else if (name == "TIMEOUT_MATCH")
        pool_.limits.match = value ? value : UNLIMITED_TIME;
    else
        pool_.limits.remaining = value;
}

void Session::show_forbidden() {
    auto& board = pool_.board();
    out_ << "FORBID " << std::setfill('0');
    for (const Move move : ALL_MOVES)
        if (board.is_foul(move))
            out_ << std::setw(2) << move.x() << std::setw(2) << move.y();
    out_ << std::setfill(' ') << '.' << std::endl;
}

void Session::dispatch(std::string_view command, std::istream& line) {
    if (command == "ABOUT")
        out_ << "name=\"PentaZen\", version=\"" PENTAZEN_VERSION
                "\", author=\"Sun Yuliang\", country=\"China\""
             << std::endl;
    else if (command == "START" || command == "RESTART")
    {
        int size;
        if (command == "START" && (!(line >> size) || size != BOARD_SIDE || !finished(line)))
            out_ << "ERROR unsupported size" << std::endl;
        else
        {
            pool_.reset();
            out_ << "OK" << std::endl;
        }
    }
    else if (command == "RECTSTART")
        out_ << "ERROR unsupported size" << std::endl;
    else if (command == "BEGIN")
        request_move();
    else if (command == "TURN")
        turn(line);
    else if (command == "TAKEBACK")
        takeback(line);
    else if (command == "BOARD")
        load_board(BoardMode::Play);
    else if (command == "YXBOARD")
        load_board(BoardMode::Analysis);
    else if (command == "SWAP2BOARD")
        load_board(BoardMode::Swap2);
    else if (command == "INFO")
        configure(line);
    else if (command == "YXHASHCLEAR")
        pool_.clear_history();
    else if (command == "YXSHOWFORBID" && pool_.board().rule() == Rule::Renju)
        show_forbidden();
    else if (command == "YXSHOWINFO")
    {
        pool_.analysis = true;
        out_ << "MESSAGE INFO MAX_HASH_SIZE 22\nMESSAGE INFO MAX_THREAD_NUM "
             << WorkerPool::MAX_THREADS << std::endl;
    }
    else
        out_ << "UNKNOWN" << std::endl;
}

void Session::run() {
    out_ << "MESSAGE PentaZen " PENTAZEN_VERSION " by Sun Yuliang" << std::endl;
    std::string text;
    while (std::getline(input_, text))
    {
        std::istringstream line(text);
        const auto         command = keyword(line);
        if (command.empty())
            continue;

        // No command mutates a position or emits a reply during a search.
        pool_.stop();
        if (command == "END")
            return;
        dispatch(command, line);
    }
    pool_.stop();
}

}  // namespace

void run_protocol(std::istream& input, std::ostream& output) {
    Session session(input, output);
    session.run();
}

}  // namespace PentaZen
