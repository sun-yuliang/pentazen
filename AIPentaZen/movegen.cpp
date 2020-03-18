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

// Generate<WLD> generates one move to win or lose. It should be called when
// bd.check_wld(offset) does not return PIECE_NONE and offset is greater than
// 0. This function is not time critical.
template <> ExtMove MoveGen::generate<WLD>(Board &bd)
{
    int offset;

    assert(bd.check_wld(offset) != PIECE_NONE);
    assert(offset > 0);

    bd.check_wld(offset);

    // side to move has F4 or B4, form C5
    if (bd.query(bd.sideToMove, F4) > 0 || bd.query(bd.sideToMove, B4) > 0)
    {
        for (auto &m : bd.mListStack[bd.pieceCnt])
            if (bd.query<US, INC>(bd.sideToMove, m, C5) > 0)
            {
                movelist.insert(m, SCORE_WIN - offset);
                return *begin();
            }
    }

    // oppo to move has F4, defend and lose
    if (bd.query(bd.oppoToMove, F4) > 0)
    {
        // cannot call bd.query in this case
        for (auto &m : bd.mListStack[bd.pieceCnt])
        {
            bd.do_move(m);
            if (bd.query_inc(bd.sideToMove, F4) < 0)
            {
                bd.undo_move();
                movelist.insert(m, -SCORE_WIN + offset);
                return *begin();
            }
            bd.undo_move();
        }
    }

    // oppo to move has several B4s, defend and lose
    if (bd.query(bd.oppoToMove, B4) >= 2)
    {
        for (auto &m : bd.mListStack[bd.pieceCnt])
            if (bd.query<OPP, DEC>(bd.sideToMove, m, B4) > 0)
            {
                movelist.insert(m, -SCORE_WIN + offset);
                return *begin();
            }
    }

    // side to move has F3 and both do not have B4, form F4
    if (bd.query(bd.sideToMove, F3) > 0 && bd.query(bd.oppoToMove, B4) == 0)
    {
        if (bd.rule == RENJU && bd.sideToMove == BLACK)
        {
            for (auto &m : bd.mListStack[bd.pieceCnt])
                if (    bd.query<US, INC>(bd.sideToMove, m, F4) == 1
                     && bd.query<US, INC>(bd.sideToMove, m, B4) == 0)
                {
                    movelist.insert(m, SCORE_WIN - offset);
                    return *begin();
                }
        }
        else
        {
            for (auto &m : bd.mListStack[bd.pieceCnt])
                if (bd.query<US, INC>(bd.sideToMove, m, F4) > 0)
                {
                    movelist.insert(m, SCORE_WIN - offset);
                    return *begin();
                }
        }
    }

    // Should not reach here since the winning or losing move must exist 
    assert(false);

    return {MOVE_NONE, SCORE_NONE};
}

// Generate one move to defend opponent's B4
template <> ExtMove MoveGen::generate<DEFEND_B4>(Board &bd)
{
    assert(is_ok(bd.B4dStack[bd.pieceCnt]));

    movelist.insert(bd.B4dStack[bd.pieceCnt]);
    return *begin();
}

// Generate moves to defend opponent's F3 or form own B4 
template <> ExtMove MoveGen::generate<DEFEND_F3>(Board &bd)
{
    // Pick F3d moves from F3 pack. Calling the query function may give wrong
    // result. Add bonus score so that these moves can be picked first.
    for (auto &i : bd.F3Stack[bd.pieceCnt])
        for (auto &m : i.F3d)
            if (m != MOVE_NONE)
                movelist.insert(m, bd.see_of(m) + SCORE_F3D_BONUS);

    for (auto &m : bd.mListStack[bd.pieceCnt])
        if (bd.query<US, INC>(bd.sideToMove, m, B4) > 0)
            movelist.insert(m, bd.see_of(m));
    
    assert(size() > 0);

    return *begin();
}

// Generate all possible moves
template <> ExtMove MoveGen::generate<ALL>(Board &bd)
{
    for (auto &m : bd.mListStack[bd.pieceCnt])
        movelist.insert(m, bd.see_of(m));

    assert(size() > 0);

    return *begin();
}

// Generate<DEFAULT> is the default move generator. Call this function when wld
// is uncertain.
template <> ExtMove MoveGen::generate<DEFAULT>(Board &bd)
{
    if (bd.query(bd.oppoToMove, B4) > 0)
        generate<DEFEND_B4>(bd);
    
    else if (bd.query(bd.oppoToMove, F3) > 0)
        generate<DEFEND_F3>(bd);

    else
        generate<ALL>(bd);
    
    assert(size() > 0);

    return *begin();
}

// MoveGen::next_move() is the most important method of the MoveGen class. It
// returns a new move every time it is called until there are no more moves left,
// picking the move with the highest score from a list of generated moves.
Move MoveGen::next_move()
{
    assert(size() > 0);

    iterator bestIt;
    Move bestMove;
    bool bestFound = false;

    // No move remains
    if (current() == end())
        return MOVE_NONE;

    // Pick ttMove first if exists
    if (!picked && ttMove != MOVE_NONE) 
    {
        bestIt = std::find_if(current(), end(), [&](const ExtMove &em)
                                                    { return em.move == ttMove; });

        // For some unknown reason, the ttMove may not exist in the move list.
        // So we need to check if it can be found.
        if (bestIt != end())
            bestFound = true;
    }

    // Choose the move with the largest see score
    if (!bestFound)
        bestIt = std::max_element(current(), end());

    assert(current() <= bestIt && bestIt < end());

    bestMove = bestIt->move;

    // Swap the picked move ahead
    movelist.swap(current(), bestIt);
    ++picked;

    return bestMove;
}

std::ostream &operator<<(std::ostream &os, const MoveGen &mg)
{
    std::cout << mg.movelist;
    return os;
}
