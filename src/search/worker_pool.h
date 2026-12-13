#pragma once

#include "game/board.h"
#include "search/search.h"
#include "search/time_control.h"
#include "search/transposition_table.h"

#include <atomic>
#include <functional>
#include <memory>
#include <thread>
#include <vector>

namespace PentaZen {

class WorkerPool;

struct SearchReport {
    RootResult result;
    uint64_t   nodes;
    int        maxPly;
    Millis     elapsed;
};

// Each worker owns a position, ordering history and a search stack. Only
// the cached scores, stop signal and completed root results cross threads.
class Worker {
public:
    Worker(WorkerPool& pool, size_t index);
    void  clear_history();
    void  reset_search();
    void  search();
    Board board;

private:
    friend class WorkerPool;
    void update_history(Move m);
    template<NodeType NT>
    Score alphabeta(Score alpha, Score beta, Depth depth, bool cautious);
    template<NodeType NT>
    Score vcf(Depth depth, bool root);

    WorkerPool&           pool;
    const size_t          index;
    Depth                 ply{};
    Depth                 iterationDepth{};
    std::atomic<int>      plyMax{0};
    std::atomic<uint64_t> nodeCnt{0};
    Pv                    rootPv{};
    SearchStack           stack{};
    CounterMoveHistory    counterMoves{};
    RootResult            previous;
};

class WorkerPool {
public:
    explicit WorkerPool(size_t hashMB = DEFAULT_HASH_MB);
    ~WorkerPool();

    // The protocol joins the previous request before changing any settings.
    void   stop();
    void   reset();
    void   resize(size_t count);
    void   resize_hash(size_t megabytes) { table.resize(megabytes); }
    void   clear_history();
    void   set_rule(Rule rule);
    void   play(Move move);
    void   undo();
    Board& board() { return workers_.front()->board; }
    size_t size() const { return workers_.size(); }

    TimeLimits                               limits;
    bool                                     analysis     = false;
    bool                                     experimental = false;
    std::function<void(const SearchReport&)> onIteration;
    std::function<void(Move)>                onMove;
    void                                     start(bool swapOpening = false);

private:
    friend class Worker;
    void         coordinate(bool swapOpening);
    void         publish(const RootResult& result);
    SearchReport report(const RootResult& result) const;

    TranspositionTable                   table;
    std::vector<std::unique_ptr<Worker>> workers_;
    std::jthread                         coordinator_;
    std::atomic<bool>                    stopping{false};
    TurnClock                            timer;
    std::atomic<Millis>                  deadline{0};
    std::mutex                           resultMutex_;
    RootResult                           best_;
};

}  // namespace PentaZen
