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

typedef NArray<Move, STACK_SIZE>    Pv;
typedef NArray<Move, MOVE_CAPACITY> CounterMoveArray;

// Stack struct keeps track of the information we need to remember from nodes
// shallower to deeper in the tree during the search
struct SearchStack {

    Pv *pv;
    Move killers[2];
    static CounterMoveArray counterMove;

    SearchStack() : pv(nullptr), killers{MOVE_NONE, MOVE_NONE} { counterMove.fill(MOVE_NONE); }

    void update_killers(Move m)
    {
        if (killers[0] != m)
        {
            killers[1] = killers[0];
            killers[0] = m;
        }
    }
};

// RootExtMove struct is a score-depth-pv triple for root nodes.
struct RootExtMove {

    Score score;
    Depth depth;
    Pv pv;

    RootExtMove() : score(SCORE_NONE), depth(DEPTH_ZERO) { pv[0] = MOVE_NONE; }

    void init(Score s, Depth d, const Pv &p)
    {
        score = s;
        depth = d;
        pv = p;
    }
};

// Search class is a wrapper for all search related functions and data
class Search {

public:
    Search();
    Search(const Search &) = delete;
    Search &operator=(const Search &) = delete;

    // Limit info from GUI
    TimePoint turnTime = 2147483647;
    TimePoint matchTime = 2147483647;
    TimePoint leftTime = 2147483647;

    bool terminate;
    bool yxprotocol = false;

    void reset();
    Move search(Board &bd);

private:
    // Alphabeta search data and stacks
    Depth ply;
    Pv rootPv;
    NArray<SearchStack, STACK_SIZE> ss;

    // High level search data and stats
    Depth plyMax;
    UInt64 nodeCnt;
    TimeMeter time;
    TimePoint timeLimit;
    std::vector<RootExtMove> rootBests;

    // Helpers
    void alphabeta_reset();
    void search_reset(Board &bd);
    void update_history(SearchStack &ss, Board &bd, Move move);
    void print_message();

    // Time management functions
    TimePoint time_for_turn(Board &bd);
    TimePoint time_for_turn_max(Board &bd);
    TimePoint time_for_turn_min(Board &bd);

    // Search functions
    void iterative(Board &bd);
    template <NodeType>
    Score alphabeta(Board &bd, Score alpha, Score beta, Depth depth, bool cutNode, bool cautious);
    template <NodeType>
    Score vcf(Board &bd, Depth depth, bool rootNode);
};

inline TimePoint Search::time_for_turn(Board &bd)
{
    return leftTime > matchTime * 0.1 ? std::min(matchTime / 60, turnTime) - 50
                                      : leftTime / ((MOVE_SIZE - bd.pieceCnt) / 2 + 10);

    // return std::max(std::min((leftTime - 10000) / 7, turnTime) - 50, TimePoint(50));
}

inline TimePoint Search::time_for_turn_max(Board &bd)
{
    return leftTime > matchTime * 0.1 ? std::min(matchTime / 60, turnTime) - 50
                                      : leftTime / ((MOVE_SIZE - bd.pieceCnt) / 2 + 10);

    // return std::max(std::min((leftTime - 10000) / 7, turnTime) - 50, TimePoint(50));
}

inline TimePoint Search::time_for_turn_min(Board &bd)
{
    return leftTime > matchTime * 0.1 ? std::min(matchTime / 60, turnTime) - 50
                                      : leftTime / ((MOVE_SIZE - bd.pieceCnt) / 2 + 10);

    // return std::max(std::min((leftTime - 10000) / 60, turnTime) - 50, TimePoint(50));
}
