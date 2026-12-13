#include "search/worker_pool.h"

#include "search/move_picker.h"

#include <stdexcept>

namespace PentaZen {

Worker::Worker(WorkerPool& owner, size_t id) :
    pool(owner),
    index(id) {}

void Worker::clear_history() {
    stack.fill({});
    counterMoves.fill(MOVE_NONE);
}

void Worker::update_history(Move m) {
    if (!is_ok(m))
        return;
    stack[ply].update_killers(m);
    if (!board.is_empty())
        counterMoves[board.last_move(1)] = m;
}

void Worker::reset_search() {
    plyMax         = 0;
    iterationDepth = DEPTH_ITERATIVE_MIN;
    nodeCnt        = 0;
    previous       = {};
}

WorkerPool::WorkerPool(size_t hashMB) :
    table(hashMB) {
    static std::once_flag tables;
    std::call_once(tables, search_init);
    resize(1);
}

WorkerPool::~WorkerPool() {
    stop();
}

void WorkerPool::stop() {
    stopping = true;
    if (coordinator_.joinable())
        coordinator_.join();
}

void WorkerPool::reset() {
    for (auto& worker : workers_)
    {
        worker->board.reset();
        worker->clear_history();
    }
    experimental = false;
}

void WorkerPool::resize(size_t count) {
    if (!count || count > 32)
        throw std::invalid_argument("thread count outside 1..32");
    // Build new workers from the live game. Changing the thread count
    // between turns must not silently restart the game.
    while (workers_.size() < count)
    {
        auto worker = std::make_unique<Worker>(*this, workers_.size());
        if (!workers_.empty())
            worker->board = board();
        workers_.push_back(std::move(worker));
    }
    workers_.resize(count);
}

void WorkerPool::clear_history() {
    table.clear();
    for (auto& worker : workers_)
        worker->clear_history();
}

void WorkerPool::set_rule(Rule rule) {
    if (board().rule() == rule)
        return;
    for (auto& worker : workers_)
        worker->board.set_rule(rule);
    clear_history();
}

void WorkerPool::play(Move move) {
    for (auto& worker : workers_)
        worker->board.do_move(move);
}

void WorkerPool::undo() {
    for (auto& worker : workers_)
        worker->board.undo_move();
}

void WorkerPool::start(bool swapOpening) {
    assert(!coordinator_.joinable());
    timer.start(limits);
    deadline = timer.budget();
    table.new_search();
    for (auto& worker : workers_)
        worker->reset_search();
    best_        = {};
    stopping     = false;
    coordinator_ = std::jthread([this, swapOpening] { coordinate(swapOpening); });
}

SearchReport WorkerPool::report(const RootResult& result) const {
    SearchReport summary{result, 0, result.depth, timer.elapsed()};
    for (const auto& worker : workers_)
    {
        summary.nodes += worker->nodeCnt.load(std::memory_order_relaxed);
        summary.maxPly = std::max(summary.maxPly, worker->plyMax.load(std::memory_order_relaxed));
    }
    return summary;
}

// Compare and publish under a single lock. A deeper heuristic estimate
// must never displace a proven result from a different worker.
void WorkerPool::publish(const RootResult& result) {
    std::lock_guard lock(resultMutex_);
    if (result.depth <= best_.depth
        || (std::abs(best_.score) > SCORE_WIN_THRESHOLD && best_.depth != DEPTH_ZERO
            && std::abs(result.score) <= SCORE_WIN_THRESHOLD))
        return;
    best_ = result;
    if ((analysis || experimental) && onIteration)
        onIteration(report(result));
}

void WorkerPool::coordinate(bool swapOpening) {
    RootResult fallback{SCORE_ZERO, Depth(1), {}};
    int        distance = 0;
    if (board().is_empty())
    {
        fallback.pv[0] = make_move(BOARD_SIDE / 2, BOARD_SIDE / 2);
    }
    else
    {
        MovePicker moves(board());
        if (board().forced_outcome(distance) != PIECE_NONE)
        {
            const auto move = moves.forced_move();
            fallback        = {move.score, Depth(distance), {move.move}};
        }
        else
        {
            // A stop request may arrive before even the first child is
            // searched. Always retain a legal, ordered response.
            fallback.pv[0] = moves.next_move().move;
            if (moves.size() > 1)
            {
                std::vector<std::jthread> helpers;
                for (size_t i = 1; i < workers_.size(); ++i)
                    helpers.emplace_back([this, i] { workers_[i]->search(); });
                workers_.front()->search();
                stopping = true;
                // Joining all helpers here protects the subsequent board update.
            }
        }
    }
    const bool  completed = best_.depth != DEPTH_ZERO;
    const auto& result    = completed ? best_ : fallback;
    if (onIteration && (!completed || (!analysis && !experimental)))
        onIteration(report(result));

    const bool swap = swapOpening && result.score <= SCORE_ZERO;
    if (!swap)
        play(result.pv[0]);
    if (onMove)
        onMove(swap ? MOVE_NONE : result.pv[0]);
}

}  // namespace PentaZen
