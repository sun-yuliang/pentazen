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
struct Thread {

    Thread(size_t n);
    virtual ~Thread();
    void start_searching();

    void clear_history();
    void update_history(Move m);

    void reset_alphabeta();
    void reset_search();

    virtual void search();
    template <NodeType NT> Score alphabeta(Score alpha, Score beta, Depth depth, bool cautious);
    template <NodeType NT> Score vcf(Depth depth, bool rootNode);

    void print_message();

    // Thread stuff
    std::thread *threadPtr;
    size_t id;
    bool searching;

    // Search data and stacks
    Board bd;
    Depth ply, itDepth;
    Pv rootPv;
    SearchStack ss;
    CounterMoveHist counterMove;

    // Search stats and results
    Depth plyMax;
    UInt64 nodeCnt;
    std::vector<RootExtMove> rootBests;
};

// MainThread is a derived struct specific for main thread
struct MainThread : public Thread {

    using Thread::Thread;

    void search() override;
};

// ThreadPool struct stores thread classes with some basic functions
struct ThreadPool : public std::vector<Thread*> {

    ~ThreadPool();
    MainThread *main() const { return static_cast<MainThread*>(front()); }

    void set_thread_num(size_t n);
    void think_and_move();

    void reset();
    void set_rule(Rule r);
    void do_move(const std::string &str);
    void do_move(Move m);
    void undo_move();
};

extern ThreadPool Threads;
