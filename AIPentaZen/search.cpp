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

// Search::search is called by the protocol functions to return a best move under
// the current board
Move Search::search(Board &bd)
{
    MoveGen mg;
    Move move;
    int offset;

    // Make the first move
    if (bd.empty())
        return make_move(BOARD_SIDE / 2, BOARD_SIDE / 2);
    
    // Check for win/lose/draw
    if (bd.check_wld(offset) != PIECE_NONE)
        return mg.generate<WLD>(bd);

    // If single move, return that
    move = mg.generate<DEFAULT>(bd);
    if (mg.size() == 1)
        return move;
    
    // Start searching!
    return iterative(bd);
}

// Search::iterative is the main iterative deepening loop. It calls alphabeta()
// repeatedly with increasing depth.
Move Search::iterative(Board &bd)
{
    Move move;

    move = alphabeta(bd, -SCORE_INF, SCORE_INF, 10).move;

    assert(move != MOVE_NONE);

    return move;
}

// Search::alphabeta is the main search function for both PV and non-PV nodes
ExtMove Search::alphabeta(Board &bd, Score alpha, Score beta, int depth)
{
    ExtMove bestEm;
    Piece piece;
    int offset;

    // Check for win/lose/draw
    if ((piece = bd.check_wld(offset)) != PIECE_NONE)
    {
          piece == bd.sideToMove ? bestEm = {MOVE_NONE,  SCORE_WIN - ply - offset}
        : piece == bd.oppoToMove ? bestEm = {MOVE_NONE, -SCORE_WIN + ply + offset}
        : piece == PIECE_DRAW    ? bestEm = {MOVE_NONE,  SCORE_DRAW}
                                 : bestEm = {MOVE_NONE,  SCORE_NONE};

        assert(bestEm.value != SCORE_NONE);
        return bestEm;
    }

    if (depth <= 0)
        return {MOVE_NONE, bd.evaluate()};

    MoveGen mg;
    Move move;
    Score score;
    mg.generate<DEFAULT>(bd);

    while ((move = mg.next_move()) != MOVE_NONE)
    {
        bd.do_move(move);
        score = -alphabeta(bd, -beta, -alpha, depth - 1).value;
        bd.undo_move();

        if (score >= beta)
            return {MOVE_NONE, beta};

        if (score > alpha)
        {
            bestEm.move = move;
            alpha = score;
        }
    }

    bestEm.value = alpha;

    return bestEm;
}
