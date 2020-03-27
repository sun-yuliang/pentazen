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

MoveGen::MoveGen(Board *bd, Move ttm)
{
    picked = 0;
    pbd = bd;
    ttMove = ttm;
    stage = ttm != MOVE_NONE ? TT_PICK : DEFAULT_INIT;
}

// MoveGen::Generate<WLD> generates one move to win or lose with its actual score.
// It should only be called when pbd->check_wld(offset) does not return PIECE_NONE
// and offset is greater than 0. This function is not time critical.
template <> ExtMove MoveGen::generate<WLD>()
{
    int offset;

    assert(pbd->check_wld(offset) != PIECE_NONE);
    assert(offset > 0);

    pbd->check_wld(offset);

    // side to move has F4 or B4, form C5
    if (pbd->query(pbd->sideToMove, F4) > 0 || pbd->query(pbd->sideToMove, B4) > 0)
    {
        for (auto &m : pbd->mListStack[pbd->pieceCnt])
            if (pbd->query<US, INC>(pbd->sideToMove, m, C5) > 0)
            {
                movelist.insert(m, SCORE_WIN - offset);
                return *begin();
            }
    }

    // oppo to move has F4, defend and lose
    if (pbd->query(pbd->oppoToMove, F4) > 0)
    {
        // cannot call pbd->query in this case
        for (auto &m : pbd->mListStack[pbd->pieceCnt])
        {
            pbd->do_move(m);
            if (pbd->query_inc(pbd->sideToMove, F4) < 0)
            {
                pbd->undo_move();
                movelist.insert(m, -SCORE_WIN + offset);
                return *begin();
            }
            pbd->undo_move();
        }
    }

    // oppo to move has several B4s, defend and lose
    if (pbd->query(pbd->oppoToMove, B4) >= 2)
    {
        movelist.insert(pbd->B4dStack[pbd->pieceCnt], -SCORE_WIN + offset);
        return *begin();
    }

    // side to move has F3 and neither has B4, form F4
    if (pbd->query(pbd->sideToMove, F3) > 0 && pbd->query(pbd->oppoToMove, B4) == 0)
    {
        for (auto &i : pbd->F3Stack[pbd->pieceCnt])
            if (i.piece == pbd->sideToMove)
            {
                movelist.insert(i.F4a[0], SCORE_WIN - offset);
                return *begin();
            }
    }

    // Should not reach here since the winning or losing move must exist 
    assert(false);

    return {MOVE_NONE, SCORE_NONE};
}

// MoveGen::generate<DEFEND_B4> generates one move to defend opponent's B4
template <> ExtMove MoveGen::generate<DEFEND_B4>()
{
    assert(is_ok(pbd->B4dStack[pbd->pieceCnt]));

    movelist.insert(pbd->B4dStack[pbd->pieceCnt], SCORE_ZERO);

    return *begin();
}

// MoveGen::generate<DEFEND_F3> generates moves to defend opponent's F3 or form
// side to move's B4. The defending moves are initialized with a bonus score.
template <> ExtMove MoveGen::generate<DEFEND_F3>()
{
    // Generate defending F3 moves from F3 pack. Calling the query function may
    // give wrong result. Add bonus so that these moves can be picked first.
    for (auto &i : pbd->F3Stack[pbd->pieceCnt])
        for (auto &m : i.F3d)
            if (m)
                movelist.insert(m, DEFEND_F3_BONUS);

    for (auto &m : pbd->mListStack[pbd->pieceCnt])
        if (pbd->query<US, INC>(pbd->sideToMove, m, B4) > 0)
            movelist.insert(m, SCORE_ZERO);
    
    assert(size() > 0);

    return *begin();
}

// MoveGen::generate<ALL> generates all possible moves
template <> ExtMove MoveGen::generate<ALL>()
{
    for (auto &m : pbd->mListStack[pbd->pieceCnt])
        movelist.insert(m, SCORE_ZERO);

    assert(size() > 0);

    return *begin();
}

// MoveGen::generate<TT_MOVE> adds the tt move to the movelist
template <> ExtMove MoveGen::generate<TT_MOVE>()
{
    // For some unknown reason, the tt move may be weird. So we need a check.
    if (pbd->mListStack[pbd->pieceCnt].contains(ttMove))
        movelist.insert(ttMove);
    
    return *begin();
}

// MoveGen::generate<DEFAULT> generates all possible moves using different ways
// automatically. Call this function when wld is uncertain.
template <> ExtMove MoveGen::generate<DEFAULT>()
{
    if (pbd->query(pbd->oppoToMove, B4) > 0)
        generate<DEFEND_B4>();
    
    else if (pbd->query(pbd->oppoToMove, F3) > 0)
        generate<DEFEND_F3>();

    else
        generate<ALL>();
    
    assert(size() > 0);

    return *begin();
}

// MoveGen::score_all() adds the see score to each move in the movelist.
void MoveGen::score_all()
{
    for (auto i = current(); i != end(); ++i)
        i->score += pbd->see_of(i->move);
}

// MoveGen::next_move() is the most important function of the MoveGen class. It
// returns a new move every time it is called until there are no more moves left,
// picking the move with the highest score from a list of generated moves.
ExtMove MoveGen::next_move()
{
    iterator bestIt;
    ExtMove bestEm;

    switch(stage)
    {
    case TT_PICK:
        generate<TT_MOVE>();
        ++stage;

        if (size() > 0)
        {
            ++picked;
            return *movelist.begin();
        }
    
    case DEFAULT_INIT:
        generate<DEFAULT>();
        score_all();
        ++stage;

    case DEFAULT_PICK:
        // No more moves
        if (current() == end())
            return {MOVE_NONE, SCORE_NONE};

        // Choose the move with the largest see value
        bestIt = std::max_element(current(), end());
        bestEm = *bestIt;

        assert(current() <= bestIt && bestIt <= end());

        // Swap the picked move ahead
        movelist.swap(current(), bestIt);
        ++picked;

        return bestEm;
    }

    // Should not reach here
    assert(false);

    return {MOVE_NONE, SCORE_NONE};
}

std::ostream &operator<<(std::ostream &os, const MoveGen &mg)
{
    std::cout << mg.movelist;
    return os;
}
