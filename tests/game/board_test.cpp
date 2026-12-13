#include "game/diagram.h"
#include "game/geometry.h"
#include "game/openings.h"
#include "search/move_picker.h"
#include "test.h"

#include <algorithm>
#include <array>
#include <fstream>
#include <initializer_list>
#include <memory>
#include <random>
#include <sstream>
#include <string>
#include <vector>

namespace PentaZen::Tests {
namespace {

void play(Board& board, std::initializer_list<Move> moves) {
    for (const Move move : moves)
    {
        PENTAZEN_CHECK(board.is_empty(move));
        board.do_move(move);
    }
}

struct Snapshot {
    ZobristKey       hash;
    std::vector<int> values;

    bool operator==(const Snapshot&) const = default;
};

Snapshot snapshot(const Board& board) {
    Snapshot result{board.hash(), {}};
    auto&    state = result.values;
    state.reserve(BOARD_CELLS * 40);
    state = {board.size(),
             static_cast<int>(board.side_to_move()),
             board.evaluate(),
             static_cast<int>(board.outcome()),
             board.block_four().index()};
    for (const Color color : COLORS)
    {
        for (const Material shape : MATERIALS)
        {
            state.push_back(board.count(color, shape));
            state.push_back(board.change(color, shape));
        }
    }
    for (const Move move : ALL_MOVES)
    {
        state.push_back(static_cast<int>(board.at(move)));
        if (!board.is_empty(move))
            continue;
        state.push_back(board.move_score(move));
        for (const Color color : COLORS)
        {
            state.push_back(board.vcf_lines(color, move));
            for (const Material shape : MATERIALS)
            {
                state.push_back(board.created(color, move, shape));
                if (shape >= B4)
                    state.push_back(board.blocked(color, move, shape));
            }
        }
    }
    return result;
}

void verify_replay(Board& board, const std::vector<Move>& moves) {
    std::vector<Snapshot> before;
    for (const Move move : moves)
    {
        PENTAZEN_CHECK(board.is_empty(move));
        before.push_back(snapshot(board));
        const auto hash = board.key_after(move);
        board.do_move(move);
        PENTAZEN_CHECK(board.hash() == hash);
        PENTAZEN_CHECK(board.last_move() == move);
    }
    const auto copy = std::make_unique<Board>(board);
    PENTAZEN_CHECK(snapshot(*copy) == snapshot(board));
    while (!before.empty())
    {
        board.undo_move();
        check(snapshot(board) == before.back(),
              "state after undo to ply " + std::to_string(board.size()));
        before.pop_back();
    }
    PENTAZEN_CHECK(board.hash() == 0 && board.is_empty());
}

// Filling the gap completes six stones. No earlier prefix contains a five.
void overline(Board& board) {
    for (const int y : {2, 3, 4, 6, 7})
        play(board, {{7, y}, {y, 0}});
    PENTAZEN_CHECK(board.outcome() == Outcome::Ongoing);
    board.do_move({7, 5});
}

}  // namespace

void coordinates() {
    PENTAZEN_CHECK(!Move{}.valid());
    PENTAZEN_CHECK(!Move{-1, 7}.valid() && !Move{6, 33}.valid());
    std::array<int, LINE_COUNT> lengths{};
    for (const Move move : ALL_MOVES)
    {
        PENTAZEN_CHECK(move.valid() && Move{move.x(), move.y()} == move);
        for (const int delta : FOUR_RAYS)
            PENTAZEN_CHECK(move.offset(delta).index() < PADDED_CELLS);
        for (const auto& line : CROSSINGS[move.index()])
        {
            PENTAZEN_CHECK(line.id >= 0 && line.id < LINE_COUNT);
            PENTAZEN_CHECK(line.offset >= 0 && line.offset < line.length);
            PENTAZEN_CHECK(!move.offset(-(line.offset + 1) * line.stride).valid());
            PENTAZEN_CHECK(!move.offset((line.length - line.offset) * line.stride).valid());
            PENTAZEN_CHECK(move.offset(-line.offset * line.stride).valid());
            PENTAZEN_CHECK(move.offset((line.length - line.offset - 1) * line.stride).valid());
            ++lengths[line.id];
        }
    }
    for (const Move move : ALL_MOVES)
        for (const auto& line : CROSSINGS[move.index()])
            PENTAZEN_CHECK(lengths[line.id] == line.length);
    PENTAZEN_CHECK(std::ranges::all_of(lengths, [](int length) { return length > 0; }));
    std::ostringstream out;
    out << Move{6, 7};
    PENTAZEN_CHECK(out.str() == "g8");
}

void undo() {
    Board             board;
    std::mt19937      rng(2021);
    std::vector<Move> squares(ALL_MOVES.begin(), ALL_MOVES.end());
    std::shuffle(squares.begin(), squares.end(), rng);
    squares.resize(52);
    verify_replay(board, squares);
    if constexpr (BOARD_SIDE == 15)
    {
        board.set_rule(Rule::Renju);
        verify_replay(board, squares);
    }
}

void openings() {
    std::ifstream input("openings.txt");
    PENTAZEN_CHECK(input);
    Board       board;
    int         count = 0;
    std::string row;
    while (std::getline(input, row))
    {
        verify_replay(board, parse_opening(row));
        ++count;
    }
    PENTAZEN_CHECK(count == 58);
}

void freestyle() {
    Board board;
    overline(board);
    PENTAZEN_CHECK(board.outcome() == Outcome::BlackWin);
    PENTAZEN_CHECK(board.count(Color::Black, C5) == 1);
    board.reset();
    PENTAZEN_CHECK(board.evaluate() == 0 && !board.block_four().valid());
}

void standard() {
    Board board(Rule::Standard);
    overline(board);
    PENTAZEN_CHECK(board.outcome() == Outcome::Ongoing);
    PENTAZEN_CHECK(board.count(Color::Black, C6) == 1);
    const auto before = snapshot(board);
    board.set_rule(Rule::Freestyle);
    PENTAZEN_CHECK(board.outcome() == Outcome::BlackWin);
    board.set_rule(Rule::Standard);
    PENTAZEN_CHECK(snapshot(board) == before);
    board.undo_move();
    PENTAZEN_CHECK(board.size() == 10);
}

void renju() {
    Board board(Rule::Renju);
    overline(board);
    PENTAZEN_CHECK(board.outcome() == Outcome::WhiteWin);
    board.undo_move();
    PENTAZEN_CHECK(board.is_foul({7, 5}));

    const Move blocked = load_diagram(board, {5, 5}, R"(
        O O O O .
        . . X . .
        . X * X .
        . . X . .
        . . . . .
    )");
    PENTAZEN_CHECK(!board.is_foul(blocked));

    // With the white stones away from the cross both threes can extend.
    const Move center{7, 7};
    board.reset();
    play(board, {{6, 7}, {0, 0}, {8, 7}, {0, 1}, {7, 6}, {0, 2}, {7, 8}, {0, 3}});
    const auto before = snapshot(board);
    PENTAZEN_CHECK(board.is_foul(center));
    PENTAZEN_CHECK(snapshot(board) == before);
    board.do_move(center);
    PENTAZEN_CHECK(board.outcome() == Outcome::WhiteWin);
    board.undo_move();
    PENTAZEN_CHECK(snapshot(board) == before);

    board.do_move({12, 1});
    const auto whiteTurn = snapshot(board);
    PENTAZEN_CHECK(board.is_foul(center));
    PENTAZEN_CHECK(snapshot(board) == whiteTurn);

    const Move doubleFour = load_diagram(board, {4, 4}, R"(
        O O . . . O O
        . . . X . . .
        . . . X . . .
        . X X * X . .
        . . . X . . .
        . . . . . . .
        O O . . . . .
    )");
    PENTAZEN_CHECK(board.is_foul(doubleFour));
}

void gomocup() {
    // Gomocup 2021, Experimental/pen_slo.html. SlowRenju chose SWAP,
    // so PentaZen plays White and has one winning square after G13.
    Board             board(Rule::Standard);
    std::ifstream     record("pen_slo.txt");
    std::string       square;
    std::vector<Move> moves;
    while (record >> square)
        moves.emplace_back(square[0] - 'a', std::stoi(square.substr(1)) - 1);
    PENTAZEN_CHECK(moves.size() == 26);
    for (std::size_t i = 0; i + 1 < moves.size(); ++i)
    {
        PENTAZEN_CHECK(board.is_empty(moves[i]));
        board.do_move(moves[i]);
        PENTAZEN_CHECK(board.outcome() == Outcome::Ongoing);
    }
    PENTAZEN_CHECK(board.side_to_move() == Color::White);
    const auto forced = board.forced_outcome();
    PENTAZEN_CHECK(forced.outcome == Outcome::WhiteWin && forced.distance == 1);
    const auto win = MovePicker(board).forced_move(forced);
    PENTAZEN_CHECK(win.move == moves.back() && win.move == Move{6, 7});
    board.do_move(win.move);
    PENTAZEN_CHECK(board.outcome() == Outcome::WhiteWin);
}

}  // namespace PentaZen::Tests
