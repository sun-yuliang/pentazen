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
    reset_all();
}

// Reset search info and stats. Call this function before search.
void Search::reset_all()
{
    // Time
    tm.reset();

    // Data members
    ply = 0;
    memset(ss, 0, sizeof(ss));
    ss[0].pv = rootPv;

    // Stats
    plyMax = 0;
    nodeCnt = 0;
}

// Reset search info. Call this function before each iteration.
void Search::reset_stack()
{
    // Data members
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
    ExtMove em;
    Move move;
    int offset;

    reset_all();

    // Make the first move
    if (bd.empty())
    {
        move = make_move(BOARD_SIDE / 2, BOARD_SIDE / 2);
        print_message(1, SCORE_NULL);
        goto search_end;
    }
    
    // Check for win/lose/draw
    if (bd.check_wld(offset) != PIECE_NONE)
    {
        em = mg.generate<WLD>(bd);
        move = em.move;
        print_message(offset, em.value);
        goto search_end;
    }

    // If single move, return that
    em = mg.generate<DEFAULT>(bd);
    if (mg.size() == 1)
    {
        move = em.move;
        print_message(1, SCORE_NULL);
        goto search_end;
    }

    // Start searching!
    move = iterative(bd);

search_end:
    return move;
}

// Search::iterative is the main iterative deepening loop. It calls alphabeta()
// repeatedly with increasing depth.
Move Search::iterative(Board &bd)
{
    Score score;

    for (int depth = MIN_ITERATIVE_DEPTH; depth <= MAX_ITERATIVE_DEPTH; ++depth)
    {
        reset_stack();
        score = alphabeta(bd, -SCORE_INF, SCORE_INF, depth);
        print_message(depth, score);
    }

    return rootPv[0];
}

// Search::alphabeta is the main search function for both PV and non-PV nodes
Score Search::alphabeta(Board &bd, Score alpha, Score beta, int depth)
{
    Piece piece;
    int offset;

    // Update search stats
    plyMax = std::max(ply, plyMax);
    ++nodeCnt;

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
    int extension, newDepth;
    int moveCnt = 0;

    // Generate moves
    mg.generate<DEFAULT>(bd);

    // Loop through all moves until no moves remain or a beta cutoff occurs
    while ((move = mg.next_move()) != MOVE_NONE)
    {
        // Branch number pruning
        if (++moveCnt > MAX_BRANCH)
            break;

        // Calculate extension
        extension = 0;

        // Calculate new depth for this move
        newDepth = depth - 1 + extension;

        // Make the move and update ss
        bd.do_move(move);
        ss[++ply].pv = childPv;

        score = -alphabeta(bd, -beta, -alpha, newDepth);
        
        // Undo move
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

void Search::print_message(int depth, Score score)
{
    assert(depth > 0);
    assert(-SCORE_INF < score && score < SCORE_INF);

    std::cout << "MESSAGE";
    std::cout << " depth " << depth << "-" << std::max(plyMax, depth);

      score >  SCORE_WIN_THRE ? std::cout << " ev " << "+V" << SCORE_WIN - score
    : score < -SCORE_WIN_THRE ? std::cout << " ev " << "-V" << SCORE_WIN + score
                              : std::cout << " ev " << score / 20;   // add readability

      nodeCnt >= 1000000000000 ? std::cout << " n " << nodeCnt / 1000000000000 << "t"
    : nodeCnt >= 1000000000    ? std::cout << " n " << nodeCnt / 1000000000 << "g"
    : nodeCnt >= 1000000       ? std::cout << " n " << nodeCnt / 1000000 << "m"
    : nodeCnt >= 1000          ? std::cout << " n " << nodeCnt / 1000 << "k"
                               : std::cout << " n " << nodeCnt;

    std::cout << " n/ms " << nodeCnt / (tm.elapsed() + 1);  // add one to avoid divided by 0
    std::cout << " tm " << tm.elapsed() + 1;

    if (rootPv[0] != MOVE_NONE)
    {
        std::cout << " pv";
        for (auto i = 0; rootPv[i] != MOVE_NONE; )
            std::cout << " " << rootPv[i++];
    }

    std::cout << std::endl;
}
