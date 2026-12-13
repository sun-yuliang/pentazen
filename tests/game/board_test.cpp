#include "search/move_picker.h"
#include "test.h"

#include <fstream>
#include <memory>
#include <random>
#include <sstream>

namespace PentaZen::Tests {
namespace {
using Snapshot = std::vector<int64_t>;

Snapshot snapshot(const Board& board) {
    Snapshot state{board.size(),
                   board.side_to_move(),
                   board.evaluate(),
                   board.outcome(),
                   static_cast<int64_t>(board.hash()),
                   board.block_four()};
    for (Piece color : {BLACK, WHITE})
        for (auto m = C6; m != MATERIAL_NUM; ++m)
        {
            state.push_back(board.count(color, m));
            state.push_back(board.change(color, m));
        }
    for (Move m = MOVE_NONE; m != MOVE_CAPACITY; ++m)
    {
        if (!is_ok(m))
            continue;
        state.push_back(board.at(m));
        if (board.is_empty(m))
        {
            state.push_back(board.move_score(m));
            for (Piece color : {BLACK, WHITE})
            {
                state.push_back(board.vcf_lines(color, m));
                for (auto shape = C6; shape <= F3; ++shape)
                    state.push_back(board.created(color, m, shape));
            }
        }
    }
    return state;
}

void verify_replay(Board& board, const std::vector<Move>& moves) {
    std::vector<Snapshot> before;
    for (Move m : moves)
    {
        CHECK(is_ok(m) && board.is_empty(m));
        before.push_back(snapshot(board));
        const auto hash = board.key_after(m);
        board.do_move(m);
        CHECK(board.hash() == hash);
        CHECK(board.last_move(1) == m);
    }
    auto copy = std::make_unique<Board>(board);
    CHECK(snapshot(*copy) == snapshot(board));
    while (!before.empty())
    {
        board.undo_move();
        CHECK(snapshot(board) == before.back());
        before.pop_back();
    }
    CHECK(board.hash() == 0 && board.is_empty());
}

// Complete a six by filling the gap. No earlier prefix has a five.
void overline(Board& board) {
    for (int y : {2, 3, 4, 6, 7})
    {
        board.do_move(make_move(7, y));
        board.do_move(make_move(y, 0));
    }
    CHECK(board.outcome() == PIECE_NONE);
    board.do_move(make_move(7, 5));
}
}  // namespace

void coordinates() {
    int count = 0;
    for (Move m = MOVE_NONE; m != MOVE_CAPACITY; ++m)
    {
        if (!is_ok(m))
            continue;
        ++count;
        CHECK(make_move(rank_of(m), file_of(m)) == m);
        for (int delta : FOUR_RAYS)
            CHECK(m + delta < MOVE_CAPACITY);
    }
    CHECK(count == MOVE_SIZE);
    std::ostringstream out;
    out << make_move(6, 7);
    CHECK(out.str() == "g8");
}

void undo() {
    auto              board = std::make_unique<Board>();
    std::mt19937      rng(2021);
    std::vector<Move> squares;
    for (Move m = MOVE_NONE; m != MOVE_CAPACITY; ++m)
        if (is_ok(m))
            squares.push_back(m);
    std::shuffle(squares.begin(), squares.end(), rng);
    squares.resize(52);
    verify_replay(*board, squares);
    if constexpr (BOARD_SIDE == 15)
    {
        board->set_rule(RENJU);
        verify_replay(*board, squares);
    }
}

void openings() {
    std::ifstream input("openings.txt");
    CHECK(input);
    auto        board = std::make_unique<Board>();
    int         count = 0;
    std::string row;
    while (std::getline(input, row))
    {
        std::replace(row.begin(), row.end(), ',', ' ');
        std::istringstream line(row);
        int                x, y;
        std::vector<Move>  moves;
        while (line >> x)
        {
            CHECK(line >> y);
            moves.push_back(make_move(BOARD_SIDE / 2 + x, BOARD_SIDE / 2 + y));
        }
        CHECK(!moves.empty());
        verify_replay(*board, moves);
        ++count;
    }
    CHECK(count == 58);
}

void freestyle() {
    Board board;
    overline(board);
    CHECK(board.outcome() == BLACK);
    CHECK(board.count(BLACK, C5) == 1);
    board.reset();
    CHECK(board.evaluate() == SCORE_ZERO && board.block_four() == MOVE_NONE);
}

void standard() {
    Board board(STANDARD);
    overline(board);
    CHECK(board.outcome() == PIECE_NONE);
    CHECK(board.count(BLACK, C6) == 1);
    board.set_rule(FREESTYLE);
    CHECK(board.outcome() == BLACK);
    board.set_rule(STANDARD);
    CHECK(board.outcome() == PIECE_NONE);
    board.undo_move();
    CHECK(board.size() == 10);
}

void renju() {
    Board board(RENJU);
    overline(board);
    CHECK(board.outcome() == WHITE);
    board.undo_move();
    CHECK(board.is_foul(make_move(7, 5)));
    board.reset();
    const Move center = make_move(7, 7);
    play(board,
         {make_move(6, 7),
          make_move(0, 0),
          make_move(8, 7),
          make_move(0, 1),
          make_move(7, 6),
          make_move(0, 2),
          make_move(7, 8),
          make_move(0, 3)});
    const auto before = snapshot(board);
    CHECK(board.is_foul(center));
    CHECK(snapshot(board) == before);
    board.do_move(center);
    CHECK(board.outcome() == WHITE);
    board.undo_move();
    CHECK(snapshot(board) == before);
    board.do_move(make_move(12, 1));
    const auto whiteTurn = snapshot(board);
    CHECK(board.is_foul(center));
    CHECK(snapshot(board) == whiteTurn);
}

void gomocup() {
    // Gomocup 2021, Experimental/pen_slo.html. SlowRenju chose SWAP,
    // so PentaZen plays White and has one winning square after G13.
    Board             board(STANDARD);
    std::ifstream     record("pen_slo.txt");
    std::string       square;
    std::vector<Move> moves;
    while (record >> square)
        moves.push_back(make_move(square[0] - 'a', std::stoi(square.substr(1)) - 1));
    CHECK(moves.size() == 26);
    for (size_t i = 0; i + 1 < moves.size(); ++i)
    {
        CHECK(board.is_empty(moves[i]));
        board.do_move(moves[i]);
        CHECK(board.outcome() == PIECE_NONE);
    }
    CHECK(board.side_to_move() == WHITE);
    int distance = 0;
    CHECK(board.forced_outcome(distance) == WHITE && distance == 1);
    const auto win = MovePicker(board).forced_move();
    CHECK(win.move == moves.back() && win.move == make_move(6, 7));
    board.do_move(win.move);
    CHECK(board.outcome() == WHITE);
}

}  // namespace PentaZen::Tests
