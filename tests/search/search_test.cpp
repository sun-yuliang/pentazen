#include "game/diagram.h"
#include "game/openings.h"
#include "search/move_picker.h"
#include "search/worker_pool.h"
#include "test.h"

#include <chrono>
#include <future>
#include <set>
#include <span>
#include <sstream>
#include <string>

namespace PentaZen::Tests {

void move_order() {
    Board board;
    board.do_move({7, 7});
    const Move hint{8, 8};
    MovePicker picker(board, 0, {hint, {}, {}});
    PENTAZEN_CHECK(picker.next_move().move == hint);
    std::set<Move> seen{hint};
    for (auto move = picker.next_move().move; move.valid(); move = picker.next_move().move)
    {
        PENTAZEN_CHECK(board.is_empty(move));
        PENTAZEN_CHECK(seen.insert(move).second);
    }
    PENTAZEN_CHECK(seen.size() == 32);
    const Move defense = load_diagram(board, {0, 0}, R"(
        X X X X *
        O . . . .
        . . O . .
        . . . . .
        . . . . O
    )");
    MovePicker block(board);
    PENTAZEN_CHECK(block.next_move().move == defense);
    PENTAZEN_CHECK(!block.next_move().move.valid());
}

void forced_moves() {
    Board      board;
    const Move left   = load_diagram(board, {3, 3}, R"(
        O . O . O .
        . . . . . .
        * X X X X .
    )");
    const auto forced = board.forced_outcome();
    PENTAZEN_CHECK(forced.outcome == Outcome::BlackWin && forced.distance == 2);
    const auto hash  = board.hash();
    const auto reply = MovePicker(board).forced_move(forced);
    PENTAZEN_CHECK(reply.move == left || reply.move == Move{8, 5});
    PENTAZEN_CHECK(reply.score == -SCORE_WIN + 2);
    PENTAZEN_CHECK(hash == board.hash() && board.size() == 7);
    PENTAZEN_CHECK(board.is_empty(reply.move));

    const Move target = load_diagram(board, {0, 0}, R"(
        X X X X *
        . . . . .
        O O . O O
    )");
    const auto win    = MovePicker(board).forced_move(board.forced_outcome());
    PENTAZEN_CHECK(win.move == target && win.score == SCORE_WIN - 1);
}

namespace {

// Capture the requested iteration independently of how far the worker
// continues before receiving stop(). The final response must be reversible.
SearchReport search_to_depth(std::span<const Move> opening, int depth) {
    using namespace std::chrono_literals;
    std::promise<SearchReport> iteration;
    auto                       ready = iteration.get_future();
    WorkerPool                 pool(4);
    for (const Move move : opening)
        pool.play(move);
    const auto hash  = pool.board().hash();
    pool.analysis    = true;
    pool.limits.turn = 30000;
    pool.onIteration = [&](const SearchReport& report) {
        if (report.result.depth == depth)
            iteration.set_value(report);
    };

    pool.start();
    PENTAZEN_CHECK(ready.wait_for(10s) == std::future_status::ready);
    pool.stop();
    pool.undo();
    PENTAZEN_CHECK(pool.board().history().size() == opening.size() && pool.board().hash() == hash);
    return ready.get();
}

std::string format_line(const PrincipalVariation& pv) {
    std::ostringstream line;
    for (const Move move : pv.moves())
    {
        if (line.tellp() > 0)
            line << ' ';
        line << move;
    }
    return line.str();
}

}  // namespace

void fixed_depth() {
    const auto report = search_to_depth(opening_at(1), 4);
    PENTAZEN_CHECK(report.maxPly == 4);
    PENTAZEN_CHECK(report.result.score == (BOARD_SIDE == 15 ? -55 : -70));
    PENTAZEN_CHECK(report.nodes == (BOARD_SIDE == 15 ? 838 : 545));
    PENTAZEN_CHECK(format_line(report.result.pv)
                   == (BOARD_SIDE == 15 ? "d5 e6 f3 e4" : "e6 g8 g7 h7"));
}

void continuous_fours() {
    // Keep this tactic away from the edge on both board sizes. A two-ply
    // iteration must append two pairs of threats and forced replies.
    const auto report = search_to_depth(opening_at(25, {8, 8}), 2);
    PENTAZEN_CHECK(report.maxPly == 6);
    PENTAZEN_CHECK(report.result.score == SCORE_WIN - 9);
    PENTAZEN_CHECK(report.nodes == (BOARD_SIDE == 15 ? 127 : 151));
    PENTAZEN_CHECK(format_line(report.result.pv) == "b10 e13 c8 c7 d8 e8");
}

void workers() {
    using namespace std::chrono_literals;
    std::promise<Move> answer;
    WorkerPool         pool(1);
    pool.play({7, 7});
    const auto hash = pool.board().hash();
    pool.resize(3);
    PENTAZEN_CHECK(pool.size() == 3 && pool.board().hash() == hash);
    pool.limits.turn = 120;
    auto result      = answer.get_future();
    pool.onMove      = [&](Move move) {
        answer.set_value(move);
    };
    pool.start();
    PENTAZEN_CHECK(result.wait_for(5s) == std::future_status::ready);
    pool.stop();
    const auto reply = result.get();
    PENTAZEN_CHECK(reply.valid() && reply != Move{7, 7});
    PENTAZEN_CHECK(pool.board().size() == 2 && pool.board().last_move() == reply);
    pool.undo();
    PENTAZEN_CHECK(pool.board().hash() == hash);

    pool.onMove = {};
    pool.start();
    pool.stop();
    PENTAZEN_CHECK(pool.board().size() == 2);
    pool.resize(1);
    pool.undo();
    PENTAZEN_CHECK(pool.board().hash() == hash);
}

}  // namespace PentaZen::Tests
