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

Search::Search()
{
    reset();
}

// Reset all search info
void Search::reset()
{
    ply = 0;
    memset(ss, 0, sizeof(ss));
    ss[0].pv = rootPv;
}

// Update Search::pv by adding current move and appending child pv
void Search::update_pv(Move *pv, Move move, Move *childPv)
{
    for (*pv++ = move; childPv && *childPv != MOVE_NONE; )
        *pv++ = *childPv++;
    *pv = MOVE_NONE;
}

// Search::search is called by the protocol functions to return a best move
// for the current board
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
    // Reset search info
    reset();
    
    alphabeta(bd, -SCORE_INF, SCORE_INF, 8);

    return rootPv[0];
}

// Search::alphabeta is the main search function for both PV and non-PV nodes
Score Search::alphabeta(Board &bd, Score alpha, Score beta, int depth)
{
    Piece piece;
    int offset;

    // Check for win/lose/draw
    if ((piece = bd.check_wld(offset)) != PIECE_NONE)
        return piece == bd.sideToMove ?  SCORE_WIN - ply - offset
             : piece == bd.oppoToMove ? -SCORE_WIN + ply + offset
             : piece == PIECE_DRAW    ?  SCORE_DRAW : SCORE_NONE;

    // Dive into quiescence search when depth reaches zero
    if (depth <= 0)
        return qsearch(bd);

    MoveGen mg;
    Move move, childPv[STACK_SIZE];
    Score score;

    // Generate moves
    mg.generate<DEFAULT>(bd);

    // Loop through all moves until no moves remain or a beta cutoff occurs
    while ((move = mg.next_move()) != MOVE_NONE)
    {
        bd.do_move(move);
        ss[++ply].pv = childPv;

        score = -alphabeta(bd, -beta, -alpha, depth - 1);
        
        bd.undo_move();
        --ply;

        if (score >= beta)
            return beta;

        if (score > alpha)
        {
            alpha = score;
            update_pv(ss[ply].pv, move, ss[ply + 1].pv);
        }
    }

    return alpha;
}

// Search::qsearch is the quienscence search function, which is called by the
// alphabeta search function when depth reaches zero
Score Search::qsearch(Board &bd)
{
    ss[ply].pv[0] = MOVE_NONE;

    return bd.evaluate();
}
