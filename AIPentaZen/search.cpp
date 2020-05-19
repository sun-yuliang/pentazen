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

extern TranspositionTable TT;

CounterMoveArray SearchStack::counterMove;

namespace {

int FutilityMoveCount[2][DEPTH_NB];         // [quiet][depth]
Depth Reduction[2][DEPTH_NB][MOVE_SIZE];    // [pv][depth][moveCnt]

constexpr Score razor_margin(Depth d)
{
    return Score(75 * static_cast<int>(d) + 50);
}

constexpr Score futility_margin(Depth d)
{
    return Score(35 * static_cast<int>(d));
}

constexpr bool is_empty(const Pv &pv)
{
    return pv[0] == MOVE_NONE;
}

inline void reset_pv(Pv &pv)
{
    pv[0] = MOVE_NONE;
}

inline Score score_to_tt(Score sc, Depth ply)
{
    return sc >  SCORE_WIN_THRE ? sc + ply
         : sc < -SCORE_WIN_THRE ? sc - ply : sc;
}

inline Score score_from_tt(Score sc, Depth ply)
{
    return sc >  SCORE_WIN_THRE ? sc - ply
         : sc < -SCORE_WIN_THRE ? sc + ply : sc;
}

// Update PV by adding current move only
void update_pv(Pv *pv, Move m)
{
    (*pv)[0] = m;
    (*pv)[1] = MOVE_NONE;
}

// Update PV by adding current move and appending child PV
void update_pv(Pv *pv, Move m, const Pv *childPv)
{
    auto i = 0;
    (*pv)[0] = m;

    while ((*childPv)[i++])
        (*pv)[i] = (*childPv)[i - 1];

    (*pv)[i] = MOVE_NONE;
}

// Update PV by adding two moves and appending child PV
void update_pv(Pv *pv, Move m0, Move m1, const Pv *childPv)
{
    auto i = 0;
    (*pv)[0] = m0;
    (*pv)[1] = m1;

    while ((*childPv)[i++])
        (*pv)[i + 1] = (*childPv)[i - 1];

    (*pv)[i + 1] = MOVE_NONE;
}

} // namespace

// Initialize lookup tables
Search::Search()
{
    for (auto i = 0; i != DEPTH_NB; ++i)
    {
        FutilityMoveCount[0][i] = std::min(int(round(5 * sqrt(i) - 2)), 8);
        FutilityMoveCount[1][i] = std::min(int(round(15 * sqrt(i) - 12)), 32);
    }

    for (auto d = 1; d != DEPTH_NB; ++d)
        for (auto mc = 1; mc != MOVE_SIZE; ++mc)
        {
            double r = log(d) * log(mc) / 2.5;

            Reduction[NonPV][d][mc] = Depth(int(round(r)));
            Reduction[PV][d][mc] = std::max(Reduction[NonPV][d][mc] - 1, DEPTH_ZERO);
        }
}

void Search::reset()
{
    TT.clear();

    for (auto &i : ss)
    {
        i.pv = nullptr;
        i.killers[0] = i.killers[1] = MOVE_NONE;
    }
    SearchStack::counterMove.fill(MOVE_NONE);
}

// Reset alphabeta search data and stacks. Call this function before each 
// iteration in Search::iterative().
void Search::alphabeta_reset()
{
    ply = DEPTH_ZERO;
    reset_pv(rootPv);
    ss[0].pv = &rootPv;
}

// Reset high level search data and stats. Call this function at the beginning
// of Search::search().
void Search::search_reset(Board &bd)
{
    alphabeta_reset();
    plyMax = DEPTH_ZERO;
    nodeCnt = 0;
    time.reset();
    timeLimit = time_for_turn(bd);
    rootBests.clear();
    terminate = false;
}

// Update history heuristic info
void Search::update_history(SearchStack &s, Board &bd, Move move)
{
    s.update_killers(move);

    if (bd.pieceCnt >= 1)
        s.counterMove[bd.last_move(1)] = move;
}

// Search::search() is the highest level search function. It is called by the
// protocol functions to return a best move for the current board.
Move Search::search(Board &bd)
{
    assert(bd.check_wld_already() == PIECE_NONE);

    MoveGen mg(&bd);
    RootExtMove rem;
    ExtMove em;
    int offset;
    bool skipSearch = false;

    search_reset(bd);

    // Make the first move
    if (!skipSearch && bd.empty())
    {
        rem.score = SCORE_ZERO;
        rem.depth = ONE_PLY;
        update_pv(&rem.pv, make_move(BOARD_SIDE / 2, BOARD_SIDE / 2));
        skipSearch = true;
    }

    // Check for win/lose/draw
    if (!skipSearch && bd.check_wld(offset) != PIECE_NONE)
    {
        em = mg.generate<WLD>();
        rem.score = em.score;
        rem.depth = Depth(offset);
        update_pv(&rem.pv, em.move);
        skipSearch = true;
    }

    // Check for unique move 
    if (!skipSearch)
    {
        em = mg.generate<MAIN>();
        if (mg.size() == 1)
        {
            rem.score = SCORE_ZERO;
            rem.depth = ONE_PLY;
            update_pv(&rem.pv, em.move);
            skipSearch = true;
        }
    }

    // Check if we could skip searching
    if (skipSearch)
    {
        rootBests.emplace_back(rem);
        print_message();
        return rootBests.crbegin()->pv[0];
    }

    // Start searching!
    iterative(bd);

    return rootBests.crbegin()->pv[0];
}

// Search::iterative() contains iterative deepening loop. It calls the alphabeta
// search repeatedly with increasing depth. The starting and ending depth is set
// by DEPTH_ITERATIVE_MIN and DEPTH_ITERATIVE_MAX. If the starting depth is too
// large and the time limit is not enough, we will not get any valid move.
void Search::iterative(Board &bd)
{
    RootExtMove rem;
    Score score;
    Depth depth = DEPTH_ITERATIVE_MIN, lastBestDepth = DEPTH_ZERO;
    double timeIncrease = 1.0;
    bool validResult = true, stopSearch = false, bestMoveChanges = false;

    while (true)
    {
        alphabeta_reset();
        score = alphabeta<PV>(bd, -SCORE_INF, SCORE_INF, depth, false, false);
        rem.init(score, depth, rootPv);

        // Have not fully searched any child of the root node. Abort and stop.
        if (terminate && is_empty(rootPv))
            validResult = false;

        // Stop the iteration if we have exceeded the time limit or have found the
        // win or lose move
        if (    terminate
            || (abs(rem.score) > SCORE_WIN_THRE && (!yxprotocol || depth >= int(SCORE_WIN - abs(rem.score)))))
            stopSearch = true;

        // Entries in rootBests should be valid and meaningful
        if (validResult)
        {
            assert(is_ok(rem.pv[0]));
            assert(is_ok(rem.score));

            // Record if best move changes
            if (rootBests.empty() || rem.pv[0] != rootBests.crbegin()->pv[0])
            {
                lastBestDepth = depth;

                if (depth >= 11 * ONE_PLY)
                    bestMoveChanges = true;
            }

            // Save the result
            rootBests.emplace_back(rem);

            // Show the best move. Do this for refreshing.
            if (yxprotocol)
                std::cout << "MESSAGE REALTIME BEST " << rank_of(rem.pv[0]) << "," << file_of(rem.pv[0]) << std::endl;
        }

        if (!stopSearch && depth < DEPTH_ITERATIVE_MAX)
        {
            // If the best move is stable over several iterations, reduce time accordingly
            if (depth >= 15 * ONE_PLY && depth > lastBestDepth * 5)
                timeIncrease *= 0.8;

            // If the best move changes, increase time to default
            if (bestMoveChanges)
            {
                timeIncrease *= 100;
                bestMoveChanges = false;
            }

            // If the best move remains, reduce time gradually
            else if (depth >= 11 * ONE_PLY)
                timeIncrease *= 0.98;

            TimePoint tmax = time_for_turn_max(bd);
            TimePoint tmin = time_for_turn_min(bd);

            // Update time limit
            timeLimit *= timeIncrease;
            timeLimit = timeLimit > tmax ? tmax
                      : timeLimit < tmin ? tmin : timeLimit;

            // Print message for every iteration
            if (yxprotocol)
                print_message();

            // Break if we do not have enough time for the next iteration
            if (time.elapsed() > timeLimit * 0.6)
                break;

            ++depth;
        }
        else
            break;
    }

    print_message();

    assert(rootBests.size() > 0);
}

// Search::alphabeta() is the search function for both PV and non-PV nodes
template <NodeType NT>
Score Search::alphabeta(Board &bd, Score alpha, Score beta, Depth depth, bool cutNode, bool cautious)
{
    // Check terminate
    if (terminate)
        return ply & 1 ? SCORE_WIN : -SCORE_WIN;

    // Check timeout
    if ((nodeCnt & 1023) == 1023 && time.elapsed() > timeLimit)
        terminate = true;

    // Update search stats
    plyMax = std::max(ply, plyMax);
    ++nodeCnt;

    const bool PvNode = NT == PV;
    const bool rootNode = ply == 0;
    Piece piece;
    int offset;

    // Check for win/lose/draw
    if ((piece = bd.check_wld(offset)) != PIECE_NONE)
        return piece == bd.sideToMove ?  SCORE_WIN - ply - offset
             : piece == bd.oppoToMove ? -SCORE_WIN + ply + offset
             : piece == PIECE_DRAW    ?  SCORE_DRAW : SCORE_NONE;

    // Victory distance pruning
    if (!rootNode)
    {
        alpha = std::max(-SCORE_WIN + ply, alpha);
        beta = std::min(SCORE_WIN - ply - 1, beta);
        if (alpha >= beta)
            return alpha;
    }

    // Static evaluation
    Score score, staticScore = bd.evaluate();

    // Return when depth reaches zero or ply reaches max depth
    if (depth <= DEPTH_ZERO || ply >= DEPTH_MAX)
    {
        // Try VCF to beat beta
        if (    staticScore < beta    
            &&  bd.query(bd.sideToMove, B3) > 0
            && (score = vcf<NT>(bd, ply, true)) > SCORE_WIN_THRE)
            return score;

        // Return static evaluation
        return staticScore;
    }

    ExtMove em;
    Move bestMove, ttMove;
    Score bestScore, ttScore; 
    Depth extension, newDepth;
    Pv childPv;
    TTEntry *tte;
    int moveCnt;
    bool ttHit, defendB4, quietNode, doFullDepthSearch;

    assert(-SCORE_INF <= alpha && alpha < beta && beta <= SCORE_INF);
    assert(PvNode || alpha == beta - 1);
    assert(DEPTH_ZERO < depth && depth < DEPTH_MAX);

    // Initialization
    bestMove = ttMove = MOVE_NONE;
    bestScore = -SCORE_INF;
    ttScore = SCORE_NONE;
    reset_pv(childPv);
    tte = nullptr;
    moveCnt = 0;
    ttHit = false;
    defendB4 = bd.query(bd.oppoToMove, B4) > 0;
    quietNode = bd.is_quiet();
    ss[ply + 2].killers[0] = ss[ply + 2].killers[1] = MOVE_NONE;

    // Transposition table lookup
    if (!bd.contains_null_move())
    {
        ttHit = TT.probe(tte, bd.key);
        ttMove = rootNode && !rootBests.empty() ? rootBests.crbegin()->pv[0]
               : ttHit                          ? tte->move() : MOVE_NONE;
        ttScore = rootNode && !rootBests.empty() ? rootBests.crbegin()->score
                : ttHit                          ? score_from_tt(tte->score(), ply) : SCORE_NONE;
    }

    // TT cutoff: win move
    if (   !PvNode
        &&  ttHit
        &&  ttScore > SCORE_WIN_THRE
        &&  tte->bound() & BOUND_LOWER)
    {
        // Update history heuristic info
        if (ttScore >= beta)
            update_history(ss[ply], bd, ttMove);

        return ttScore;
    }

    // TT cutoff: fail high move
    if (   !PvNode
        &&  ttHit
        &&  tte->depth() >= depth
        && (ttScore >= beta ? (tte->bound() & BOUND_LOWER)
                            : (tte->bound() & BOUND_UPPER)))
    {
        // Update history heuristic info
        if (ttScore >= beta)
            update_history(ss[ply], bd, ttMove);

        return ttScore;
    }

    // Skip early pruning if opponent has B4
    if (defendB4)
        goto moves_loop;

    // Check if the score in TT is more accurate
    if (   !cautious 
        &&  ttHit 
        && (tte->bound() & (ttScore > staticScore ? BOUND_LOWER : BOUND_UPPER)))
        staticScore = ttScore;

    // Razoring
    if (   depth <= 4 * ONE_PLY
        && staticScore <= alpha - razor_margin(depth))
        return alphabeta<NT>(bd, alpha, beta, DEPTH_ZERO, cutNode, cautious);

    // Extended Futility pruning
    if (   !rootNode
        &&  depth <= 6 * ONE_PLY
        &&  staticScore - futility_margin(depth) >= beta
        &&  staticScore < SCORE_WIN_THRE)
        return staticScore;

    // Null move pruning
    if (   !PvNode
        && !bd.contains_null_move()
        &&  quietNode
        &&  depth >= 7 * ONE_PLY
        &&  staticScore >= beta)
    {
        bd.do_null_move();
        Score nullScore = -alphabeta<NonPV>(bd, -beta, -beta + 1, depth / 2, !cutNode, cautious);
        bd.undo_null_move();

        if (nullScore >= beta)
            return nullScore;
    }

    // Internal iterative deepening
    if (   !ttMove
        && !bd.contains_null_move()
        &&  depth >= 7 * ONE_PLY)
    {
        alphabeta<NT>(bd, alpha, beta, depth / 2, cutNode, cautious);

        ttHit = TT.probe(tte, bd.key);
        ttMove = ttHit ? tte->move() : MOVE_NONE;
        ttScore = ttHit ? score_from_tt(tte->score(), ply) : SCORE_NONE;
    }

moves_loop:

    Move cm = bd.pieceCnt >= 1 ? ss[ply].counterMove[bd.last_move(1)] : MOVE_NONE;
    MoveGen mg(&bd, MAIN_TT, ttMove, false, ss[ply].killers, cm);

    // Loop through all moves until no moves remain or a beta cutoff occurs
    while ((em = mg.next_move()).move)
    {
        if (!rootNode && !cautious)
        {
            // Move count pruning
            if (++moveCnt > FutilityMoveCount[quietNode][depth])
                break;
        }
        else
        {
            // Move count pruning with low see verification
            if (   ++moveCnt > FutilityMoveCount[quietNode][depth]
                &&   em.score < SEE_THRESHOLD)
                break;
        }

        // Show real time analysis
        if (yxprotocol && rootNode && time.elapsed() > 100)
            std::cout << "MESSAGE REALTIME POS " << rank_of(em.move) << "," << file_of(em.move) << std::endl;

        // Calculate new depth for this move
        newDepth = depth - (defendB4 ? DEPTH_ZERO : ONE_PLY);

        assert(newDepth >= DEPTH_ZERO);

        // Make the move
        ss[++ply].pv = &childPv;
        bd.do_move(em.move);

        // LMR Search. Moves will be re-searched at full depth if fail high.
        if (depth >= 3 * ONE_PLY && moveCnt > 1)
        {
            Depth r = Reduction[PvNode][depth][moveCnt];
/*
            // Decrease reduction for exact PV nodes
            if (PvNode && ttHit && tte->bound() == BOUND_EXACT)
                r -= ONE_PLY;

            // Increase reduction for cut nodes
            if (cutNode)
                r += 2 * ONE_PLY;
*/
            Depth d = std::max(newDepth - std::max(r, DEPTH_ZERO), ONE_PLY);

            score = -alphabeta<NonPV>(bd, -alpha - 1, -alpha, d, true, cautious);

            doFullDepthSearch = score > alpha && d != newDepth;
        }
        else
            doFullDepthSearch = !PvNode || moveCnt > 1;

        // Full depth search when LMR is skipped or fails high
        if (doFullDepthSearch)
            score = -alphabeta<NonPV>(bd, -alpha - 1, -alpha, newDepth, !cutNode, cautious);

        // For PV nodes only, do a full PV search on the first move or after a fail
        // high (in the latter case search only if score < beta), otherwise let the
        // parent node fail low with score <= alpha and try another move.
        if (PvNode && (moveCnt == 1 || (score > alpha && (rootNode || score < beta))))
            score = -alphabeta<PV>(bd, -beta, -alpha, newDepth, false, cautious);

        // Do verification search if we find a win move. Fake wins may occur though
        // most of them are eliminated.
        if (    PvNode
            && !cautious
            &&  score > SCORE_WIN_THRE)
        {
            Score s = -alphabeta<PV>(bd, -SCORE_WIN_THRE, -SCORE_WIN_THRE + 1, newDepth, false, true);

            // If fails low, do cautious re-search
            if (s < SCORE_WIN_THRE)
                score = -alphabeta<PV>(bd, -beta, -alpha, newDepth, false, true);
        }

        // Un-make the move
        bd.undo_move();
        --ply;

        // If terminate is set, return without updating anything
        if (terminate)
            return bestScore;

        // Alpha-beta pruning and PV update
        if (score > bestScore)
        {
            bestScore = score;

            if (score > alpha)
            {
                bestMove = em.move;

                // Do not update PV when fails high at root node. This may happen
                // when aspiration windows are applied
                if (PvNode && (!rootNode || score < beta))
                {
                    assert(ss[ply + 1].pv);
                    update_pv(ss[ply].pv, em.move, ss[ply + 1].pv);
                }

                if (PvNode && score < beta)
                    alpha = score;
                else
                {
                    assert(score >= beta);
                    break;
                }
            }
        }

        // Show real time analysis
        if (yxprotocol && rootNode && time.elapsed() > 100)
        {
            std::cout << "MESSAGE REALTIME DONE " << rank_of(em.move) << "," << file_of(em.move) << std::endl;

            if (is_ok(bestMove))
                std::cout << "MESSAGE REALTIME BEST " << rank_of(bestMove) << "," << file_of(bestMove) << std::endl;
        }
    }

    // Update history heuristic info
    if (bestMove)
        update_history(ss[ply], bd, bestMove);

    // Save results in TT
    if (!bd.contains_null_move())
    {
        Bound bound = bestScore >= beta  ? BOUND_LOWER
                    : PvNode && bestMove ? BOUND_EXACT : BOUND_UPPER;

        tte->save(bd.key, bestMove, score_to_tt(bestScore, ply), bound, depth);
    }

    // Clear real time analysis
    if (yxprotocol && rootNode)
        std::cout << "MESSAGE REALTIME R" << std::endl;

    assert(is_ok(bestScore));

    return bestScore;
}

// VCF search function
template <NodeType NT>
Score Search::vcf(Board &bd, Depth depth, bool rootNode)
{
    const bool PvNode = NT == PV;
    Piece piece;
    int offset;

    if (!rootNode)
    {
        // Update search stats
        plyMax = std::max(ply, plyMax);
        ++nodeCnt;

        // Check for win/lose/draw
        if ((piece = bd.check_wld(offset)) != PIECE_NONE)
            return piece == bd.sideToMove ?  SCORE_WIN - ply - offset
                 : piece == bd.oppoToMove ? -SCORE_WIN + ply + offset
                 : piece == PIECE_DRAW    ?  SCORE_DRAW : SCORE_NONE;

        // Return when depth reaches zero or ply reaches max depth
        if (depth <= DEPTH_ZERO || ply >= DEPTH_MAX)
            return SCORE_ZERO;
    }

    assert(DEPTH_ZERO < depth && depth < DEPTH_MAX);

    ExtMove em;
    Move b4d;
    Score score, bestScore = -SCORE_INF;
    Pv childPv;
    int moveCnt = 0;
    reset_pv(childPv);

    MoveGen mg(&bd, VCF_TT, MOVE_NONE, rootNode);

    // Loop through all moves until no moves remain or a win move is found
    while ((em = mg.next_move()).move != MOVE_NONE)
    {
        ++moveCnt;

        // Move count pruning
        if (!rootNode && moveCnt > 2)
            break;

        ply += 2 * ONE_PLY;
        ss[ply].pv = &childPv;

        bd.do_move(em.move);

        // Check for win/lose/draw
        if ((piece = bd.check_wld(offset)) != PIECE_NONE)
        {
            bd.undo_move();
            ply -= 2 * ONE_PLY;

            if (piece == bd.sideToMove)
            {
                if (PvNode)
                    update_pv(ss[ply].pv, em.move);

                return SCORE_WIN - ply - offset;
            }
            else
            {
                --moveCnt;
                continue;
            }
        }

        bd.do_move(b4d = bd.defend_B4());

        score = vcf<NT>(bd, depth - 2, false);

        bd.undo_move();
        bd.undo_move();
        ply -= 2 * ONE_PLY;

        // Stop the loop once a win move is found
        if (score > SCORE_WIN_THRE)
        {
            bestScore = score;

            if (PvNode)
            {
                assert(ss[ply + 2].pv);
                update_pv(ss[ply].pv, em.move, b4d, ss[ply + 2].pv);
            }

            break;
        }
    }

    return bestScore;
}

void Search::print_message()
{
    if (!OUTPUT_MESSAGE)
        return;

    assert(!rootBests.empty());

    RootExtMove rem = *rootBests.crbegin();

    assert(is_ok(rem.pv[0]));
    assert(is_ok(rem.score));
    assert(rem.depth > DEPTH_ZERO);

    std::cout << "MESSAGE dep " << rem.depth << "-" << std::max(plyMax, rem.depth);

      rem.score >  SCORE_WIN_THRE ? std::cout << " sc " << "+V" << SCORE_WIN - rem.score
    : rem.score < -SCORE_WIN_THRE ? std::cout << " sc " << "-V" << SCORE_WIN + rem.score
                                  : std::cout << " sc " << rem.score;

      nodeCnt >= 1000000000000 ? std::cout << " nd " << (nodeCnt + 1) / 1000000000000 << "t"
    : nodeCnt >= 1000000000    ? std::cout << " nd " << (nodeCnt + 1) / 1000000000 << "g"
    : nodeCnt >= 1000000       ? std::cout << " nd " << (nodeCnt + 1) / 1000000 << "m"
    : nodeCnt >= 1000          ? std::cout << " nd " << (nodeCnt + 1) / 1000 << "k"
                               : std::cout << " nd " <<  nodeCnt + 1;

    std::cout << " tm " << time.elapsed() + 1;
    std::cout << " sp " << (nodeCnt + 1) / (time.elapsed() + 1);  // add one to ensure positive

    if (yxprotocol && !is_empty(rem.pv))
    {
        std::cout << " pv";
        for (auto i = 0; rem.pv[i]; ++i)
        {
            assert(is_ok(rem.pv[i]));
            std::cout << " " << rem.pv[i];
        }
    }

    std::cout << std::endl;
}
