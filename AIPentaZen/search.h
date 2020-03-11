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

// Search class is a wrapper for all search related functions and data
class Search {
    
public:
    Search() : ply(0) { }
    Search(const Search &) = delete;
    Search &operator=(const Search &) = delete;

    Move search(Board &bd);

private:
    int ply;

    Move iterative(Board &bd);
    ExtMove alphabeta(Board &bd, Score alpha, Score beta, int depth);
};
