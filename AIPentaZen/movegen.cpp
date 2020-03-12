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
#include "search.h"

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
            if (bd.query<US, INC>(bd.sideToMove, m, C5))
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
            if (bd.query<OPP, DEC>(bd.sideToMove, m, B4))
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
                if (bd.query<US, INC>(bd.sideToMove, m, F4))
                {
                    movelist.insert(m, SCORE_WIN - offset);
                    return *begin();
                }
        }
    }

    // Should not reach here for the winning or losing move must exist 
    assert(false);

    return {MOVE_NONE, SCORE_NONE};
}

// Generate one move to defend opponent's B4
template <> ExtMove MoveGen::generate<DEFEND_B4>(Board &bd)
{
    for (auto &m : bd.mListStack[bd.pieceCnt])
        if (bd.query<OPP, DEC>(bd.sideToMove, m, B4))
        {
            movelist.insert(m);
            return *begin();
        }

    assert(false);

    return {MOVE_NONE, SCORE_NONE};
}

// Generate moves to defend opponent's F3 or form own B4 
template <> ExtMove MoveGen::generate<DEFEND_F3>(Board &bd)
{
    for (auto &m : bd.mListStack[bd.pieceCnt])
        if (   bd.query<OPP, DEC>(bd.sideToMove, m, F3)
            || bd.query<US, INC>(bd.sideToMove, m, B4))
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

// Generate<DEFAULT> is the default move generator when bd.check_wld() is PIECE_NONE
template <> ExtMove MoveGen::generate<DEFAULT>(Board &bd)
{
    if (bd.query(bd.oppoToMove, B4))
        generate<DEFEND_B4>(bd);
    
    else if (bd.query(bd.oppoToMove, F3))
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

    Move ret;

    if (picked >= size())
        return MOVE_NONE;

    if (!picked)
        std::partial_sort(begin(), begin() + std::min(size(), MAX_BRANCH), end(), std::greater<ExtMove>());

    ret = current()->move;
    ++picked;

    return ret;
}

std::ostream &operator<<(std::ostream &os, const MoveGen &mg)
{
    std::cout << mg.movelist;
    return os;
}
