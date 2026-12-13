#pragma once

#include "game/board.h"
#include "search/search_types.h"
#include "search/time_control.h"
#include "search/transposition_table.h"

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>

namespace PentaZen {

class SearchWorker;

struct SearchReport {
    RootResult    result;
    std::uint64_t nodes;
    int           maxPly;
    Millis        elapsed;
};

/// The protocol owns this pool and calls stop() before accessing the board,
/// changing settings or starting another request. Callbacks run on workers.
class WorkerPool {
public:
    static constexpr std::size_t MAX_THREADS = 32;

    explicit WorkerPool(std::size_t hashMiB = TranspositionTable::DEFAULT_MIB);
    ~WorkerPool();

    void                      reset();
    void                      resize(std::size_t count);
    void                      resize_hash(std::size_t megabytes) { table_.resize(megabytes); }
    void                      clear_history();
    void                      set_rule(Rule rule);
    void                      play(Move move);
    void                      undo();
    [[nodiscard]] Board&      board() noexcept;
    [[nodiscard]] std::size_t size() const noexcept { return workers_.size(); }

    /// Even an immediate stop completes the request with an ordered fallback.
    void start(bool swapOpening = false);
    void stop();

    TimeLimits                               limits;
    bool                                     analysis     = false;
    bool                                     experimental = false;
    std::function<void(const SearchReport&)> onIteration;
    std::function<void(Move)>                onMove;

private:
    friend class SearchWorker;

    void                       coordinate(bool swapOpening);
    void                       run_workers();
    void                       publish(const RootResult& result);
    [[nodiscard]] SearchReport report(const RootResult& result) const noexcept;

    TranspositionTable                         table_;
    std::vector<std::unique_ptr<SearchWorker>> workers_;
    std::jthread                               coordinator_;
    std::atomic<bool>                          stopping_{false};
    TurnClock                                  timer_;
    std::atomic<Millis>                        deadline_{0};
    std::mutex                                 resultMutex_;
    RootResult                                 best_;
};

}  // namespace PentaZen
