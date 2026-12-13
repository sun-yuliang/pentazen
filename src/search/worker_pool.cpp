#include "search/worker_pool.h"

#include "search/move_picker.h"
#include "search/search.h"

#include <algorithm>
#include <cassert>
#include <stdexcept>
#include <utility>

namespace PentaZen {

WorkerPool::WorkerPool(std::size_t hashMiB) :
    table_(hashMiB) {
    resize(1);
}

WorkerPool::~WorkerPool() {
    stop();
}

Board& WorkerPool::board() noexcept {
    return workers_.front()->board();
}

void WorkerPool::stop() {
    stopping_ = true;
    if (coordinator_.joinable())
        coordinator_.join();
}

void WorkerPool::reset() {
    for (auto& worker : workers_)
    {
        worker->board().reset();
        worker->clear_history();
    }
    experimental = false;
}

void WorkerPool::resize(std::size_t count) {
    if (!count || count > MAX_THREADS)
        throw std::invalid_argument("thread count outside 1..32");

    // New helpers join the live game by replaying the coordinator's history.
    while (workers_.size() < count)
    {
        auto worker = std::make_unique<SearchWorker>(*this, workers_.size());
        if (!workers_.empty())
            worker->board() = board();
        workers_.push_back(std::move(worker));
    }
    workers_.resize(count);
}

void WorkerPool::clear_history() {
    table_.clear();
    for (auto& worker : workers_)
        worker->clear_history();
}

void WorkerPool::set_rule(Rule rule) {
    if (board().rule() == rule)
        return;
    for (auto& worker : workers_)
        worker->board().set_rule(rule);
    clear_history();
}

void WorkerPool::play(Move move) {
    for (auto& worker : workers_)
        worker->board().do_move(move);
}

void WorkerPool::undo() {
    for (auto& worker : workers_)
        worker->board().undo_move();
}

void WorkerPool::start(bool swapOpening) {
    assert(!coordinator_.joinable());
    timer_.start(limits);
    deadline_ = timer_.budget();
    table_.new_search();
    for (auto& worker : workers_)
        worker->reset_search();
    best_        = {};
    stopping_    = false;
    coordinator_ = std::jthread([this, swapOpening] { coordinate(swapOpening); });
}

SearchReport WorkerPool::report(const RootResult& result) const noexcept {
    SearchReport summary{result, 0, result.depth, timer_.elapsed()};
    for (const auto& worker : workers_)
    {
        summary.nodes += worker->nodes();
        summary.maxPly = std::max(summary.maxPly, worker->max_ply());
    }
    return summary;
}

void WorkerPool::publish(const RootResult& result) {
    std::lock_guard lock(resultMutex_);
    if (result.depth <= best_.depth)
        return;
    // A deeper heuristic estimate cannot displace another worker's forced result.
    if (best_.depth && is_decisive(best_.score) && !is_decisive(result.score))
        return;

    best_ = result;
    if ((analysis || experimental) && onIteration)
        onIteration(report(result));
}

void WorkerPool::run_workers() {
    // The local jthreads join here before the coordinator reads best_ or
    // plays the final move on any board.
    std::vector<std::jthread> helpers;
    helpers.reserve(workers_.size() - 1);
    for (std::size_t i = 1; i < workers_.size(); ++i)
        helpers.emplace_back([this, i] { workers_[i]->search(); });
    workers_.front()->search();
    stopping_ = true;
}

void WorkerPool::coordinate(bool swapOpening) {
    RootResult fallback{0, 1, {}};
    if (board().is_empty())
    {
        fallback.pv.set(CENTER);
    }
    else
    {
        MovePicker moves(board());
        const auto forced = board().forced_outcome();
        if (forced.outcome != Outcome::Ongoing)
        {
            const auto choice = moves.forced_move(forced);
            fallback.score    = choice.score;
            fallback.depth    = forced.distance;
            fallback.pv.set(choice.move);
        }
        else
        {
            fallback.pv.set(moves.next_move().move);
            if (moves.size() > 1)
                run_workers();
        }
    }

    const bool  completed = best_.depth > 0;
    const auto& result    = completed ? best_ : fallback;
    if (onIteration && (!completed || (!analysis && !experimental)))
        onIteration(report(result));

    const bool swap = swapOpening && result.score <= 0;
    if (!swap)
        play(result.pv.first());
    if (onMove)
        onMove(swap ? Move{} : result.pv.first());
}

}  // namespace PentaZen
