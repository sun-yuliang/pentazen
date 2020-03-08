/*      _____                __    ______
 *     / ___ \              / /   /___  /
 *    / /__/ /___  ____  __/ /_______/ /    ____  ____
 *   / _____/ __ \/ __ \/_   _/ __  / /    / __ \/ __ \
 *  / /    /  ___/ / / / / /_/ /_/ / /____/  ___/ / / /
 * /_/     \____/_/ /_/ /___/\__,_/______/\____/_/ /_/
 *
 * PentaZen, a Gomoku/Renju playing engine developed by Sun Yuliang.
 */

#include "movegen.h"

// Generate all pseudo-legal moves with score
template <> void MoveGen::generate<ALL>(const Board &bd)
{

}

// Generate at most one move to defend opponent's B4
template <> void MoveGen::generate<DEFEND_B4>(const Board &bd)
{

}

// Generate moves to defend opponent's F3 or form own B4 with score
template <> void MoveGen::generate<DEFEND_F3>(const Board &bd)
{

}

// Generate at most one winning move 
template <> void MoveGen::generate<WIN>(const Board &bd)
{

}

// Generate at most losing move 
template <> void MoveGen::generate<LOSE>(const Board &bd)
{

}

// Generate all legal moves for side to move
template <> void MoveGen::generate<LEGAL>(const Board &bd)
{
    movelist.reset();
}
