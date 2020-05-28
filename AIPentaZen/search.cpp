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
#include "thread.h"
#include "tt.h"

namespace {

// Sizes and phases of the skip-blocks, used for distributing search depths across the threads
constexpr int SkipSize[20]  = { 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 4, 4, 4, 4, 4, 4, 4, 4 };
constexpr int SkipPhase[20] = { 0, 1, 0, 1, 2, 3, 0, 1, 2, 3, 4, 5, 0, 1, 2, 3, 4, 5, 6, 7 };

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

// Update pv by adding current move only
void update_pv(Pv *pv, Move m)
{
    (*pv)[0] = m;
    (*pv)[1] = MOVE_NONE;
}

// Update pv by adding current move and appending child pv
void update_pv(Pv *pv, Move m, const Pv *childPv)
{
    auto i = 0;
    (*pv)[0] = m;

    while ((*childPv)[i++])
        (*pv)[i] = (*childPv)[i - 1];

    (*pv)[i] = MOVE_NONE;
}

// Update pv by adding two moves and appending child pv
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

// Initialize lookup tables. Call at startup.
void search_init()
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

// Thread::reset_alphabeta() should be called before each alphabeta iteration
void Thread::reset_alphabeta()
{
    ply = DEPTH_ZERO;
    reset_pv(rootPv);
    ss[0].pv = &rootPv;
}

// Thread::reset_search() should be called before the whole search
void Thread::reset_search()
{
    Time.reset();
    Time.update_turn_time();
    Time.terminate = false;

    itDepth = Depth(MIN_ITERATIVE_DEPTH);
    plyMax = DEPTH_ZERO;
    nodeCnt = 0;
    rootBests.clear();
    reset_alphabeta();
}

// MainThread::search() is called by the main thread to search from the root
// position and output the result to GUI
void MainThread::search()
{
    assert(bd.check_wld_already() == PIECE_NONE);

    MoveGen mg(&bd);
    RootExtMove rem;
    ExtMove em;
    int offset;
    bool skipSearch = false;

    if (bd.check_wld_already() != PIECE_NONE)
    {
        std::cout << "0,0" << std::endl;
        return;
    }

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
    }
    else
    {
        TT.new_search();

        // Start other threads
        for (Thread *th : Threads)
            if (th != this)
                th->start_searching();

        // Start searching
        Thread::search();
    }

    Time.terminate = true;

    // Output the result
    bd.do_move(rootBests.back().pv[0]);
    std::cout << rank_of(rootBests.back().pv[0]) << "," << file_of(rootBests.back().pv[0]) << std::endl;

    searching = false;
}

// Thread::search() is the main iterative deepening loop. It calls alphabeta()
// repeatedly with increasing depth until the designated thinking time has been
// consumed, or the maximum search depth is reached.
void Thread::search()
{
    RootExtMove rem;
    Score score;
    Depth lastBestDepth = DEPTH_ZERO;
    MainThread *mainThread = (this == Threads.main() ? Threads.main() : nullptr);
    double timeIncrease = 1.0;
    bool validResult = true, breakSearch = false, bestMoveChanges = false;

    while (true)
    {
        // Distribute search depths across the helper threads
        if (!mainThread)
        {
            int i = (id - 1) % 20;
            if (((itDepth + SkipPhase[i]) / SkipSize[i]) % 2)
            {
                ++itDepth;
                continue;
            }
        }

        rem.score = -SCORE_INF;

        // Check other threads for this depth
        for (Thread *th : Threads)
            if (!th->rootBests.empty())
            {
                RootExtMove tmp = th->rootBests.back();

                // If found, use the highest score one
                if (tmp.depth >= itDepth && tmp.score > rem.score)
                    rem.set(tmp.score, itDepth, tmp.pv);
            }

        // Skip this depth if any other thread has finished it
        if (rem.score > -SCORE_INF)
            goto skip_alphabeta;

        reset_alphabeta();
        score = alphabeta<PV>(-SCORE_INF, SCORE_INF, itDepth, false);
        rem.set(score, itDepth, rootPv);

        // Have not fully searched any child of the root node. Abort and stop.
        if (Time.terminate && is_empty(rootPv))
            validResult = false;

        // Stop the iteration if we have exceeded the time limit or have found the
        // win or lose move
        if (    Time.terminate
            || (abs(rem.score) > SCORE_WIN_THRE && (!Time.yxprotocol || itDepth >= int(SCORE_WIN - abs(rem.score)))))
            breakSearch = true;

skip_alphabeta:
        // Entries in rootBests should be valid and meaningful
        if (validResult)
        {
            assert(is_ok(rem.pv[0]));
            assert(is_ok(rem.score));

            // Record if best move changes
            if (rootBests.empty() || rem.pv[0] != rootBests.back().pv[0])
            {
                lastBestDepth = itDepth;

                if (itDepth >= 11 * ONE_PLY)
                    bestMoveChanges = true;
            }

            // Save the result
            rootBests.emplace_back(rem);

            // Yixin board real time analysis: best move
            if (Time.yxprotocol && mainThread)
                std::cout << "MESSAGE REALTIME BEST " << rank_of(rem.pv[0]) << "," << file_of(rem.pv[0]) << std::endl;
        }

        if (!breakSearch && itDepth < DEPTH_ITERATIVE_MAX)
        {
            if (mainThread)
            {
                // If the best move is stable over several iterations, reduce time accordingly
                if (itDepth >= 15 * ONE_PLY && itDepth > lastBestDepth * 5)
                    timeIncrease *= 0.8;

                // If the best move changes, increase time to default
                if (bestMoveChanges)
                {
                    timeIncrease *= 100;
                    bestMoveChanges = false;
                }

                // If the best move remains, reduce time gradually
                else if (itDepth >= 11 * ONE_PLY)
                    timeIncrease *= 0.98;

                // Update turn time
                Time.turnTime *= timeIncrease;
                Time.turnTime = Time.turnTime > Time.turnTimeMax ? Time.turnTimeMax
                              : Time.turnTime < Time.turnTimeMin ? Time.turnTimeMin : Time.turnTime;

                // Print every iteration message in yixin board
                if (Time.yxprotocol)
                    print_message();
            }

            // Break if we do not have enough time for the next iteration
            if (Time.elapsed() > Time.turnTime * 0.6)
                break;

            ++itDepth;
        }
        else
            break;
    }

    assert(rootBests.size() > 0);

    if (mainThread)
        print_message();
    else
        searching = false;
}

// Thread::alphabeta() is the search function for both pv and non-pv nodes
template <NodeType NT> Score Thread::alphabeta(Score alpha, Score beta, Depth depth, bool cautious)
{
    // Check stop search
    if (Time.terminate)
        return ply & 1 ? SCORE_WIN : -SCORE_WIN;

    // Check timeout
    if ((nodeCnt & 1023) == 1023 && Time.elapsed() > Time.turnTime)
        Time.terminate = true;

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
            && (score = vcf<NT>(ply, true)) > SCORE_WIN_THRE)
            return score;

        // Return static evaluation
        return staticScore;
    }

    MainThread *mainThread;
    ExtMove em;
    Move bestMove, ttMove;
    Score bestScore, ttScore; 
    Depth newDepth;
    Pv childPv;
    TTEntry *tte;
    int moveCnt;
    bool ttHit, defendB4, quietNode, doFullDepthSearch;

    assert(-SCORE_INF <= alpha && alpha < beta && beta <= SCORE_INF);
    assert(PvNode || alpha == beta - 1);
    assert(DEPTH_ZERO < depth && depth < DEPTH_MAX);

    // Initialization
    mainThread = (this == Threads.main() ? Threads.main() : nullptr);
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
        tte = TT.probe(bd.zkey, ttHit);
        ttMove = rootNode && !rootBests.empty() ? rootBests.back().pv[0]
               : ttHit                          ? tte->move() : MOVE_NONE;
        ttScore = rootNode && !rootBests.empty() ? rootBests.back().score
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
            update_history(ttMove);

        return ttScore;
    }

    // TT cutoff: fail high/low move
    if (   !PvNode
        &&  ttHit
        &&  tte->depth() >= depth
        &&  ttScore != SCORE_NONE   // Possible in case of TT access race
        && (ttScore >= beta ? (tte->bound() & BOUND_LOWER)
                            : (tte->bound() & BOUND_UPPER)))
    {
        // Update history heuristic info
        if (ttScore >= beta)
            update_history(ttMove);

        return ttScore;
    }

    // Skip early pruning if opponent has B4
    if (defendB4)
        goto moves_loop;

    // Check if the score in TT is more accurate
    if (    ttHit 
        && (tte->bound() & (ttScore > staticScore ? BOUND_LOWER : BOUND_UPPER)))
        staticScore = ttScore;

    // Razoring
    if (   depth <= 4 * ONE_PLY
        && staticScore <= alpha - razor_margin(depth))
        return alphabeta<NT>(alpha, beta, DEPTH_ZERO, cautious);

    // Extended Futility pruning
    if (   !rootNode
        &&  depth <= 6 * ONE_PLY
        &&  staticScore - futility_margin(depth) >= beta
        &&  staticScore < SCORE_WIN_THRE)   // Do not return not verified wins
        return staticScore;

    // Null move pruning
    if (   !PvNode
        && !bd.contains_null_move()
        &&  quietNode
        &&  depth >= 7 * ONE_PLY
        &&  staticScore >= beta)
    {
        bd.do_null_move();
        Score nullScore = -alphabeta<NonPV>(-beta, -beta + 1, depth / 2, cautious);
        bd.undo_null_move();

        if (nullScore >= beta)
            return nullScore;
    }

    // Internal iterative deepening
    if (   !ttMove
        && !bd.contains_null_move()
        &&  depth >= 7 * ONE_PLY)
    {
        alphabeta<NT>(alpha, beta, depth / 2, cautious);

        tte = TT.probe(bd.zkey, ttHit);
        ttMove = ttHit ? tte->move() : MOVE_NONE;
        ttScore = ttHit ? score_from_tt(tte->score(), ply) : SCORE_NONE;
    }

moves_loop:

    Move cm = bd.pieceCnt >= 1 ? counterMove[bd.last_move(1)] : MOVE_NONE;
    MoveGen mg(&bd, MAIN_TT, ttMove, false, ss[ply].killers, cm);

    // Loop through all moves until no moves remain or a beta cutoff occurs
    while ((em = mg.next_move()).move)
    {
        if (ply >= 2 * ONE_PLY && !cautious)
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

        // Yixin Board real time analysis: searching move
        if (Time.yxprotocol && mainThread && rootNode && Time.elapsed() > 100)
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
            Depth d = std::max(newDepth - std::max(Reduction[PvNode][depth][moveCnt], DEPTH_ZERO), ONE_PLY);

            score = -alphabeta<NonPV>(-alpha - 1, -alpha, d, cautious);

            doFullDepthSearch = score > alpha && d != newDepth;
        }
        else
            doFullDepthSearch = !PvNode || moveCnt > 1;

        // Full depth search when LMR is skipped or fails high
        if (doFullDepthSearch)
            score = -alphabeta<NonPV>(-alpha - 1, -alpha, newDepth, cautious);

        // For pv nodes only, do a full pv search on the first move or after a fail
        // high (in the latter case search only if score < beta), otherwise let the
        // parent node fail low with score <= alpha and try another move.
        if (PvNode && (moveCnt == 1 || (score > alpha && (rootNode || score < beta))))
            score = -alphabeta<PV>(-beta, -alpha, newDepth, cautious);

        // Do verification search if we find a win move
        if (    PvNode
            && !cautious
            &&  score > SCORE_WIN_THRE)
        {
            Score s = -alphabeta<PV>(-SCORE_WIN_THRE, -SCORE_WIN_THRE + 1, newDepth, true);

            // If fails low, do cautious re-search
            if (s < SCORE_WIN_THRE)
                score = -alphabeta<PV>(-beta, -alpha, newDepth, true);
        }

        // Un-make the move
        bd.undo_move();
        --ply;

        // If stop search is set, return without updating anything
        if (Time.terminate)
            return bestScore;

        // Alpha-beta pruning and pv update
        if (score > bestScore)
        {
            bestScore = score;

            if (score > alpha)
            {
                bestMove = em.move;

                // Do not update pv when fails high at root node. This may happen
                // when aspiration windows are applied
                if (PvNode && (!rootNode || score < beta))
                {
                    assert(ss[ply + 1].pv);
                    update_pv(ss[ply].pv, em.move, ss[ply + 1].pv);
                }

                // Update alpha
                if (PvNode && score < beta)
                    alpha = score;

                // Fail high
                else
                {
                    assert(score >= beta);
                    break;
                }
            }
        }

        // Yixin board real time analysis: finished move and best move
        if (Time.yxprotocol && mainThread && rootNode && Time.elapsed() > 100)
        {
            std::cout << "MESSAGE REALTIME DONE " << rank_of(em.move) << "," << file_of(em.move) << std::endl;

            if (is_ok(bestMove))
                std::cout << "MESSAGE REALTIME BEST " << rank_of(bestMove) << "," << file_of(bestMove) << std::endl;
        }
    }

    if (bestMove)
        update_history(bestMove);

    // Save results in TT
    if (!bd.contains_null_move())
    {
        Bound bound = bestScore >= beta  ? BOUND_LOWER
                    : PvNode && bestMove ? BOUND_EXACT : BOUND_UPPER;

        tte->save(bd.zkey, bestMove, score_to_tt(bestScore, ply), bound, depth);
    }

    // Yixin board real time analysis: refresh
    if (Time.yxprotocol && mainThread && rootNode)
        std::cout << "MESSAGE REALTIME REFRESH" << std::endl;

    assert(is_ok(bestScore));

    return bestScore;
}

// Thread::vcf() is the vcf search function
template <NodeType NT> Score Thread::vcf(Depth depth, bool rootNode)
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

        // Make the move to form B4
        ply += 2 * ONE_PLY;
        ss[ply].pv = &childPv;
        bd.do_move(em.move);

        // Check sudden win/lose/draw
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

        // Make the move to defend B4
        bd.do_move(b4d = bd.defend_B4());

        score = vcf<NT>(depth - 2, false);

        // Un-make two moves
        bd.undo_move();
        bd.undo_move();
        ply -= 2 * ONE_PLY;

        // Break once a win move is found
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

// Thread::print_message() outputs iterative deepening info
void Thread::print_message()
{
    if (!OUTPUT_MESSAGE)
        return;

    assert(!rootBests.empty());

    RootExtMove &rem = rootBests.back();
    UInt64 n = 0;

    assert(is_ok(rem.pv[0]));
    assert(is_ok(rem.score));
    assert(rem.depth > DEPTH_ZERO);

    std::cout << "MESSAGE dep " << rem.depth << "-" << std::max(plyMax, rem.depth);

      rem.score >  SCORE_WIN_THRE ? std::cout << " sc " << "+V" << SCORE_WIN - rem.score
    : rem.score < -SCORE_WIN_THRE ? std::cout << " sc " << "-V" << SCORE_WIN + rem.score
                                  : std::cout << " sc " << rem.score;

    for (Thread *th : Threads)
        n += th->nodeCnt;

      n >= 1000000000000 ? std::cout << " nd " << (n + 1) / 1000000000000 << "t"
    : n >= 1000000000    ? std::cout << " nd " << (n + 1) / 1000000000 << "g"
    : n >= 1000000       ? std::cout << " nd " << (n + 1) / 1000000 << "m"
    : n >= 1000          ? std::cout << " nd " << (n + 1) / 1000 << "k"
                         : std::cout << " nd " <<  n + 1;

    std::cout << " tm " << Time.elapsed() + 1;
    std::cout << " sp " << (n + 1) / (Time.elapsed() + 1);  // add one to ensure positive

    if (Time.yxprotocol && !is_empty(rem.pv))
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
