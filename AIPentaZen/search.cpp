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
#include "tt.h"

namespace {

TranspositionTable TT;

int FutilityMoveCounts[DEPTH_NB];

} // namespace

// Initialize various lookup tables
Search::Search()
{
    for(auto i = 0; i != DEPTH_NB; ++i)
        FutilityMoveCounts[i] = std::min(int(round(5.4 * i + 1.6)), MAX_BRANCH);
}

// Calculate the following search time limit
void Search::update_time_limit()
{
    timeLimit = std::min(leftTime / TIME_DIVIDER, turnTime) - TIME_RESERVE;
}

// Reset alphabeta search data and stacks. Call this function before each 
// iteration in Search::iterative().
void Search::reset_alphabeta()
{
    ply = 0;
    terminate = false;
    memset(ss, 0, sizeof(ss));
    ss[0].pv = rootPv;
    rootPv[0] = MOVE_NONE;
}

// Reset high level search data and stats. Call this function at the beginning
// of Search::search().
void Search::reset_search()
{
    reset_alphabeta();
    plyMax = 0;
    nodeCnt = 0;
    update_time_limit();
    time.reset();
    bestList.clear();
}

// Update pv by adding current move and appending child pv
void Search::update_pv(Move *pv, Move move, Move *childPv)
{
    for (*pv++ = move; childPv && *childPv != MOVE_NONE; )
        *pv++ = *childPv++;
    *pv = MOVE_NONE;
}

// Search::search() is the highest level search function. It is called by the
// protocol functions to return a best move for the current board.
Move Search::search(Board &bd)
{
    MoveGen mg(MOVE_NONE);
    ExtMove em;
    Move move;
    int offset;

    reset_search();

    // Make the first move
    if (bd.empty())
    {
        move = make_move(BOARD_SIDE / 2, BOARD_SIDE / 2);
        print_message(1, SCORE_NULL);
        return move;
    }
    
    // Check for win/lose/draw
    if (bd.check_wld(offset) != PIECE_NONE)
    {
        em = mg.generate<WLD>(bd);
        move = em.move;
        print_message(offset, em.score);
        return move;
    }

    // If single move, return the move
    em = mg.generate<DEFAULT>(bd);
    if (mg.size() == 1)
    {
        move = em.move;
        print_message(1, SCORE_NULL);
        return move;
    }

    // Start searching!
    move = iterative(bd);

#if 0
    // Branch number
    int cnt = 1;
    mg.generate<DEFAULT>(bd);

    while (mg.next_move(*this) != move)
        ++cnt;

    std::cout << "MESSAGE " << cnt << std::endl;
#endif

    return move;
}

// Search::iterative() contains iterative deepening loop. It calls the alphabeta
// search repeatedly with increasing depth.
Move Search::iterative(Board &bd)
{
    ExtMove em;
    Score score;
    Depth depth = DEPTH_ITERATIVE_MIN;
    bool stop = false;

    while (depth <= DEPTH_ITERATIVE_MAX)
    {
        reset_alphabeta();
        score = alphabeta(bd, -SCORE_INF, SCORE_INF, depth);
        em = {rootPv[0], score};

        // Have not fully searched any node at root. Use the best move and score
        // from the last search.
        if (terminate && em.move == MOVE_NONE)
            em = *bestList.crbegin();

        // Have not finished the last search, not enough time remaining, or have
        // found the winning or losing move. Stop the iteration.
        if (   terminate
            || time.elapsed() > timeLimit * ITERATIVE_BREAK_PCT
            || abs(em.score) > SCORE_WIN_THRE)
            stop = true;

        assert(is_ok(em.move));
        assert(is_ok(em.score));

        // Save the best move and score of this iteration
        bestList.emplace_back(em);
        if (ITERATIVE_MESSAGE)
            print_message(depth, em.score);

        if (!stop)
            ++depth;
        else
        {
            if (!ITERATIVE_MESSAGE)
                print_message(depth, em.score);
            break;
        }
    }

    assert(bestList.size() > 0);

    return bestList.crbegin()->move;
}

// Search::alphabeta() is the search function for both PV and non-PV nodes
Score Search::alphabeta(Board &bd, Score alpha, Score beta, Depth depth)
{
    // Check terminate
    if (terminate)
        return ply & 1 ? SCORE_WIN : -SCORE_WIN;

    // Check timeout
    if (time.elapsed() > timeLimit)
        terminate = true;

    const bool rootNode = ply == 0;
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
   
    // Return static evaluation when depth reaches zero
    if (depth <= DEPTH_ZERO)
        return bd.evaluate();
           
    // Victory distance pruning
    if (!rootNode)
    {
        alpha = std::max(-SCORE_WIN + ply, alpha);
        beta = std::min(SCORE_WIN - ply - 1, beta);
        if (alpha >= beta)
            return alpha;
    }

    Move move, bestMove, ttMove, childPv[STACK_SIZE];
    Score score, bestScore, ttScore;
    Depth extension, newDepth;
    TTEntry *tte;
    Bound bound;
    int moveCnt;
    bool ttHit, isQuiet; 

    // Initialization
    bestMove = MOVE_NONE;
    childPv[0] = MOVE_NONE;
    bestScore = -SCORE_INF;
    tte = nullptr;
    moveCnt = 0;
    isQuiet = bd.is_quiet();

    // Transposition table lookup
    ttHit = TT.probe(tte, bd.key);
    ttMove = rootNode && !bestList.empty() ? bestList.crbegin()->move
           : ttHit                         ? tte->move() : MOVE_NONE;
    ttScore = rootNode && !bestList.empty() ? bestList.crbegin()->score
            : ttHit                         ? tte->score() : SCORE_NONE;
        
    // Generate moves
    MoveGen mg(ttMove);
    mg.generate<DEFAULT>(bd);

    // Loop through all moves until no moves remain or a beta cutoff occurs
    while ((move = mg.next_move(*this)) != MOVE_NONE)
    {
        // Branch number pruning
        if (++moveCnt > FutilityMoveCounts[depth])
            break;

        // Calculate extension
        extension = DEPTH_ZERO;

        // Extend one ply when opponent has B4
        if (bd.query(bd.oppoToMove, B4))
            extension = ONE_PLY;

        // Calculate new depth for this move
        newDepth = depth - ONE_PLY + extension;

        assert(newDepth >= DEPTH_ZERO);

        // Recursion
        ss[++ply].pv = childPv;

        // Use see value to get evaluation if the child node is leaf and
        // board and move are both quiet
        if (newDepth == DEPTH_ZERO && isQuiet && bd.is_quiet(move))
        {
            // Update search stats
            plyMax = std::max(ply, plyMax);
            ++nodeCnt;
            score = -bd.evaluate(move);
        }
        else
        {
            bd.do_move(move);
            score = -alphabeta(bd, -beta, -alpha, newDepth);
            bd.undo_move();
        }

        --ply;

        // If should terminate, nothing will be updated
        if (terminate)
            break;

        if (score > bestScore)
        {
            bestScore = score;

            if (score > alpha)
            {
                bestMove = move;
                update_pv(ss[ply].pv, move, ss[ply + 1].pv);

                // Update alpha. Always alpha < beta.
                if (score < beta)
                    alpha = score;
                
                // Fail high
                else
                    break;
            }
        }
    }

    // Store result in transposition table
    bound = bestScore >= beta     ? BOUND_LOWER
          : bestMove != MOVE_NONE ? BOUND_EXACT : BOUND_UPPER;
    tte->save(bd.key, bestMove, bestScore, bound, depth);

    assert(-SCORE_INF < bestScore && bestScore < SCORE_INF);

    return bestScore;
}

void Search::print_message(int depth, Score score)
{
    assert(depth > 0);
    assert(is_ok(score));

    if (!OUTPUT_MESSAGE)
        return;

    std::cout << "MESSAGE";
    std::cout << " depth " << depth << "-" << std::max(plyMax, depth);

      score >  SCORE_WIN_THRE ? std::cout << " ev " << "+V" << SCORE_WIN - score
    : score < -SCORE_WIN_THRE ? std::cout << " ev " << "-V" << SCORE_WIN + score
                              : std::cout << " ev " << score;

      nodeCnt >= 1000000000000 ? std::cout << " n " << nodeCnt / 1000000000000 << "t"
    : nodeCnt >= 1000000000    ? std::cout << " n " << nodeCnt / 1000000000 << "g"
    : nodeCnt >= 1000000       ? std::cout << " n " << nodeCnt / 1000000 << "m"
    : nodeCnt >= 1000          ? std::cout << " n " << nodeCnt / 1000 << "k"
                               : std::cout << " n " << nodeCnt;

    if (TIME_VARIANT_MESSAGE)
    {
        std::cout << " n/ms " << nodeCnt / (time.elapsed() + 1);  // add one to avoid divided by 0
        std::cout << " tm " << time.elapsed() + 1;
    }

    if (rootPv[0] != MOVE_NONE)
    {
        std::cout << " pv";
        for (auto i = 0; rootPv[i] != MOVE_NONE; )
            std::cout << " " << rootPv[i++];
    }

    std::cout << std::endl;
}
