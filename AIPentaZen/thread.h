/*      _____                __    ______
 *     / ___ \              / /   /___  /
 *    / /__/ /___  ____  __/ /_______/ /    ____  ____
 *   / _____/ __ \/ __ \/_   _/ __  / /    / __ \/ __ \
 *  / /    /  ___/ / / / / /_/ /_/ / /____/  ___/ / / /
 * /_/     \____/_/ /_/ /___/\__,_/______/\____/_/ /_/
 *
 * PentaZen, a Gomoku/Renju playing engine developed by Sun Yuliang.
 */

#pragma once

#include <thread>

#include "board.h"
#include "search.h"

// Thread struct keeps together all thread and search related stuff
class Thread {

public:
    Thread(size_t n);
    virtual ~Thread();

    void clear_history();
    void reset_search();
    void start_searching();

    Board bd;
    bool searching;

protected:
    void update_history(Move m);
    void reset_alphabeta();
    void print_message();

    virtual void search();
    template <NodeType NT> Score alphabeta(Score alpha, Score beta, Depth depth, bool cautious);
    template <NodeType NT> Score vcf(Depth depth, bool rootNode);

    // Thread stuff
    std::thread *threadPtr;
    size_t id;

    // Search data and stacks
    Depth ply, itDepth;
    Pv rootPv;
    SearchStack ss;
    CounterMoveHistory counterMoves;

    // Search stats and results
    std::vector<RootExtMove> rootBests;
};

// MainThread is a derived struct specific for main thread
class MainThread : public Thread {

public:
    using Thread::Thread;

private:
    void search() override;
};

// ThreadPool struct keeps a vector of all threads, with some basic functions.
// Data members are shared by all threads.
struct ThreadPool : public std::vector<Thread*> {

    ~ThreadPool();

    MainThread *main() const { return static_cast<MainThread*>(front()); }

    void set_thread_num(size_t n);
    void clear_history();
    void think_and_move();

    void reset();
    void set_rule(Rule r);
    bool is_empty(Move m) const;
    bool is_foul(Move m) const;

    void do_move(int r, int f);
    void do_move(const std::string &str);
    void do_move(Move m);
    void undo_move();

    void update_turn_time_limits();

    // Time limits
    TimePoint timeoutTurn = 2147483647;
    TimePoint timeoutMatch = 2147483647;
    TimePoint timeLeft = 2147483647;

    TimePoint turnTime;
    TimePoint turnTimeMax;
    TimePoint turnTimeMin;

    TimeManagement timer;

    // Shared variables
    Rule rule = FREESTYLE;
    bool yxprotocol = false;
    bool terminate;
    Depth plyMax;
    UInt64 nodeCnt;
};

extern ThreadPool Threads;
