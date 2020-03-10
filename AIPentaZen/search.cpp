/*      _____                __    ______
 *     / ___ \              / /   /___  /
 *    / /__/ /___  ____  __/ /_______/ /    ____  ____
 *   / _____/ __ \/ __ \/_   _/ __  / /    / __ \/ __ \
 *  / /    /  ___/ / / / / /_/ /_/ / /____/  ___/ / / /
 * /_/     \____/_/ /_/ /___/\__,_/______/\____/_/ /_/
 *
 * PentaZen, a Gomoku/Renju playing engine developed by Sun Yuliang.
 */

#include "search.h"

namespace {

ExtMove iterative(Board &bd)
{
    // The program should not reach here
    for (auto m = Move(0); m != MOVE_CAPACITY; ++m)
        if (bd.is_empty(m))
            return {m, SCORE_INVALID};

    assert(false);

    return {MOVE_NULL, SCORE_INVALID};
}

} // namespace

ExtMove main_search(Board &bd)
{
    if (bd.empty())
        return {make_move(BOARD_SIDE / 2, BOARD_SIDE / 2), SCORE_NULL};
    else
        return iterative(bd);
}

