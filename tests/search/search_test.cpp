#include "search/move_picker.h"
#include "search/worker_pool.h"
#include "test.h"

#include <future>
#include <set>

namespace PentaZen::Tests {

void move_order() {
    Board board;
    board.do_move(make_move(7, 7));
    const Move hint = make_move(8, 8);
    MovePicker picker(board, hint, DEPTH_ZERO);
    CHECK(picker.next_move().move == hint);
    std::set<Move> seen{hint};
    for (auto m = picker.next_move().move; m != MOVE_NONE; m = picker.next_move().move)
    {
        CHECK(board.is_empty(m));
        CHECK(seen.insert(m).second);
    }
    CHECK(seen.size() == 32);
    board.reset();
    play(board,
         {make_move(0, 0),
          make_move(0, 1),
          make_move(1, 0),
          make_move(2, 2),
          make_move(2, 0),
          make_move(4, 4),
          make_move(3, 0)});
    MovePicker block(board);
    CHECK(block.next_move().move == make_move(4, 0));
    CHECK(block.next_move().move == MOVE_NONE);
}

void cache() {
    TranspositionTable table(1);
    const Move         move = make_move(7, 7);
    CHECK(!table.probe(0));
    table.save(0, move, Score(81), BOUND_EXACT, Depth(10));
    const auto entry = table.probe(0);
    CHECK(entry && entry->score == 81 && entry->move == move);
    table.save(0, MOVE_NONE, Score(22), BOUND_UPPER, Depth(1));
    CHECK(table.probe(0)->score == 81);
    table.save(0, MOVE_NONE, Score(22), BOUND_EXACT, Depth(1));
    CHECK(table.probe(0)->move == move);
    CHECK(entry->score == 81);
    table.clear();
    // All four low keys map to one cluster. A recent deep entry survives.
    for (int i = 1; i <= 4; ++i)
    {
        table.new_search();
        table.save(i, move, Score(i), BOUND_LOWER, Depth(i + 1));
    }
    CHECK(!table.probe(1));
    CHECK(table.probe(4)->bound() == BOUND_LOWER);
    table.resize(2);
    CHECK(!table.probe(4));
    for (int i = 0; i < 64; ++i)
        table.new_search();
    table.save(5, move, Score(0), BOUND_EXACT, Depth(1));
    CHECK(table.probe(5)->move == move);
}

void clock_budget() {
    TurnClock timer;
    timer.start({1000, 120000, 120000});
    CHECK(timer.budget() == 950);
    timer.start({30000, 120000, 120000});
    const auto initial = timer.budget();
    CHECK(timer.adjust(false, 6) == initial);
    CHECK(timer.adjust(false, 7) < initial);
    CHECK(timer.adjust(true, 8) == initial);
    timer.start({20, 100, 5});
    CHECK(timer.budget() <= 5);
    timer.start({1000, 7, 500});
    CHECK(timer.budget() <= 7);
    timer.start({});
    CHECK(timer.budget() <= 5000);
}

void workers() {
    using namespace std::chrono_literals;
    std::promise<Move> answer;
    WorkerPool         pool(1);
    pool.play(make_move(7, 7));
    const auto hash = pool.board().hash();
    pool.resize(3);
    CHECK(pool.board().hash() == hash);
    pool.limits.turn = 120;
    auto result      = answer.get_future();
    pool.onMove      = [&](Move m) {
        answer.set_value(m);
    };
    pool.start();
    CHECK(result.wait_for(5s) == std::future_status::ready);
    pool.stop();
    const auto reply = result.get();
    CHECK(is_ok(reply) && reply != make_move(7, 7));
    CHECK(pool.board().size() == 2 && pool.board().last_move(1) == reply);
    pool.undo();
    CHECK(pool.board().hash() == hash);
    pool.onMove = {};
    pool.start();
    pool.stop();
    CHECK(pool.board().size() == 2);
    pool.resize(1);
    pool.undo();
    CHECK(pool.board().hash() == hash);
}

}  // namespace PentaZen::Tests
