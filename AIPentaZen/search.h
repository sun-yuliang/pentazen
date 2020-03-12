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
#include "timeman.h"

// Stack struct keeps track of the information we need to remember from
// nodes shallower to deeper in the tree during the search
struct SearchStack {
    Move *pv;
};

// Search class is a wrapper for all search related functions and data
class Search {

public:
    Search();
    Search(const Search &) = delete;
    Search &operator=(const Search &) = delete;

    Move search(Board &bd);

private:
    // Data members
    int ply;
    SearchStack ss[STACK_SIZE];
    Move rootPv[STACK_SIZE];

    // Stats
    TimeManagement tm;
    int plyMax;
    UInt64 nodeCnt;

    // Helper functions
    void reset_all();
    void reset_stack();
    void update_pv(Move *pv, Move move, Move *childPv);
    void print_message(int depth, Score score);

    // Search functions
    Move iterative(Board &bd);
    Score alphabeta(Board &bd, Score alpha, Score beta, int depth);
    Score qsearch(Board &bd);
};
