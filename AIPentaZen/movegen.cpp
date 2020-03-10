/*      _____                __    ______
 *     / ___ \              / /   /___  /
 *    / /__/ /___  ____  __/ /_______/ /    ____  ____
 *   / _____/ __ \/ __ \/_   _/ __  / /    / __ \/ __ \
 *  / /    /  ___/ / / / / /_/ /_/ / /____/  ___/ / / /
 * /_/     \____/_/ /_/ /___/\__,_/______/\____/_/ /_/
 *
 * PentaZen, a Gomoku/Renju playing engine developed by Sun Yuliang.
 */

#include <algorithm>

#include "movegen.h"

MoveGen::MoveGen()
{
    ;
}

// Generate at most one move to win
template <> void MoveGen::generate<WIN>(const Board &bd)
{

}

// Generate at most one move to lose
template <> void MoveGen::generate<LOSE>(const Board &bd)
{

}

// Generate at most one move to defend opponent's B4
template <> void MoveGen::generate<DEFEND_B4>(const Board &bd)
{
    for (auto &m : bd.mListStack[bd.pieceCnt])
        if (bd.query<OPP, DEC>(bd.sideToMove, m, {B4}))
        {
            movelist.insert(m);
            break;
        }
}

// Generate moves to defend opponent's F3 or form own B4 
template <> void MoveGen::generate<DEFEND_F3>(const Board &bd)
{
    for (auto &m : bd.mListStack[bd.pieceCnt])
        if (   bd.query<OPP, DEC>(bd.sideToMove, m, {F3})
            || bd.query<US, INC>(bd.sideToMove, m, {B4}))
            movelist.insert(m, bd.see_of(m));
}

// Generate all moves if no forced move 
template <> void MoveGen::generate<ALL>(const Board &bd)
{
    for (auto &m : bd.mListStack[bd.pieceCnt])
        movelist.insert(m, bd.see_of(m));
}

// Generate all legal moves for side to move
template <> void MoveGen::generate<LEGAL>(const Board &bd)
{
    reset();

    if (false)
        generate<WIN>(bd);

    else if (false)
        generate<LOSE>(bd);

    else if (bd.query(bd.oppoToMove, B4))
        generate<DEFEND_B4>(bd);
    
    else if (bd.query(bd.oppoToMove, F3))
        generate<DEFEND_F3>(bd);

    else
        generate<ALL>(bd);
}
