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

// Stack struct keeps track of the information we need to remember from
// nodes shallower to deeper in the tree during the search
struct SearchStack {
    Move *pv;
};

// Search class is a wrapper for all search related functions and data
class Search {

    friend class MoveGen;

public:
    Search() = default;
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
    int ply;
    bool terminate;
    SearchStack ss[STACK_SIZE];
    Move rootPv[STACK_SIZE];

    // High level search data and stats
    int plyMax;
    UInt64 nodeCnt;
    TimePoint timeLimit;
    TimeManagement time;
    std::vector<ExtMove> bestList;

    // Helpers
    void update_time_limit();
    void reset_alphabeta();
    void reset_search();
    void update_pv(Move *pv, Move move, Move *childPv);
    void print_message(int depth, Score score);

    // Search functions
    Move iterative(Board &bd);
    Score alphabeta(Board &bd, Score alpha, Score beta, int depth);
    Score qsearch(Board &bd);
};
