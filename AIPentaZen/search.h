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

enum NodeType { NonPV, PV };

typedef NArray<Move, STACK_SIZE> Pv;

// Stack struct keeps track of the information we need to remember from nodes
// shallower to deeper in the tree during the search
struct SearchStack {

    SearchStack() : pv(nullptr), staticScore(SCORE_NONE) { }

    Pv *pv;
    Score staticScore;
};

// RootExtMove struct is a score-depth-pv triple for root nodes.
struct RootExtMove {

    RootExtMove() : score(SCORE_NONE), depth(DEPTH_ZERO) { pv[0] = MOVE_NONE; }
    void init(Score s, Depth d, const Pv &p)
    {
        score = s;
        depth = d;
        pv = p;
    }

    Score score;
    Depth depth;
    Pv pv;
};

// Search class is a wrapper for all search related functions and data
class Search {

public:
    Search();
    Search(const Search &) = delete;
    Search &operator=(const Search &) = delete;

    // Limit info from GUI
    TimePoint turnTime;
    TimePoint matchTime;
    TimePoint leftTime;
    UInt64 maxMemory;

    Move search(Board &bd);

private:
    // Alphabeta search data and stacks
    bool terminate;
    Depth ply;
    Pv rootPv;
    NArray<SearchStack, STACK_SIZE> ss;

    // High level search data and stats
    Depth plyMax;
    UInt64 nodeCnt;
    TimePoint timeLimit;
    TimeMeter time;
    std::vector<RootExtMove> rootBests;

    // Helpers
    void update_time_limit();
    void alphabeta_reset();
    void search_reset();
    void update_pv(Pv *pv, Move move);
    void update_pv(Pv *pv, Move move, const Pv *childPv);
    void print_message();

    // Search functions
    void iterative(Board &bd);
    template <NodeType>
    Score alphabeta(Board &bd, Score alpha, Score beta, Depth depth, bool cutNode);
};
