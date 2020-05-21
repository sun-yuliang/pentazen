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

#include "board.h"
#include "search.h"

// Thread class keeps together all the thread-related stuff, mostly search-related.
class Thread {

public:
    Thread() { }
    virtual void search();

    void reset_alphabeta();
    void reset_search();

    void clear_history();
    void update_history(Move m);

    template <NodeType NT> Score alphabeta(Score alpha, Score beta, Depth depth, bool cautious);
    template <NodeType NT> Score vcf(Depth depth, bool rootNode);

    void print_message();

    // Time limits from GUI
    TimePoint turnTime = 2147483647;
    TimePoint matchTime = 2147483647;
    TimePoint leftTime = 2147483647;

    // Time limits for one search
    TimePoint time_for_turn();
    TimePoint time_for_turn_max();
    TimePoint time_for_turn_min();

    // Time control variables
    TimePoint timeLimit;
    TimeMeter time;
    bool stopSearch;

    // Search data and stacks
    Board bd;
    Depth ply;
    Pv rootPv;
    SearchStack ss;
    CounterMoveHist counterMove;

    // Search stats and results
    Depth plyMax;
    UInt64 nodeCnt;
    std::vector<RootExtMove> rootBests;

    // Others
    bool yxprotocol = false;
};

// MainThread is a derived class specific for main thread
class MainThread : public Thread {

public:
    void search() override;
    Move bestMove;
};
