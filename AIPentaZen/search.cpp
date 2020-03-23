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

// Global transposition table
TranspositionTable TT;

namespace {

int FutilityMoveCount[DEPTH_NB];                // [depth]
int FutilityMargin[MAX_FUTILITY_DEPTH + 1];     // [depth]
int RazoringMargin[MAX_FUTILITY_DEPTH + 1];     // [depth]
Depth Reduction[2][2][DEPTH_NB][MOVE_SIZE];     // [pv][improving][depth][moveCnt]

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

} // namespace

// Initialize various lookup tables
Search::Search()
{
    for (auto i = 0; i != DEPTH_NB; ++i)
        FutilityMoveCount[i] = std::min(int(4.91 * i - 1.2), MAX_BRANCH);

    for (auto i = 0; i != MAX_FUTILITY_DEPTH + 1; ++i)
        FutilityMargin[i] = round(24.40 * i + 115.93);

    for (auto i = 0; i != MAX_FUTILITY_DEPTH + 1; ++i)
        RazoringMargin[i] = round(17.80 * i + 130.20);

    for (auto imp = 0; imp != 2; ++imp)
        for (auto d = 1; d != DEPTH_NB; ++d)
            for (auto mc = 1; mc != MOVE_SIZE; ++mc)
            {
                double r = log(d) * log(mc) / 2;

                Reduction[NonPV][imp][d][mc] = Depth(int(round(r)));
                Reduction[PV][imp][d][mc] = std::max(Reduction[NonPV][imp][d][mc] - 1, DEPTH_ZERO);

                if (!imp && r > 1.0)
                    ++Reduction[NonPV][imp][d][mc];
            }
}

// Calculate the following search time limit
void Search::update_time_limit()
{
    timeLimit = std::min(matchTime / TIME_DIVIDER, turnTime) - TIME_RESERVE;
}

// Reset alphabeta search data and stacks. Call this function before each 
// iteration in Search::iterative().
void Search::alphabeta_reset()
{
    terminate = false;
    ply = DEPTH_ZERO;
    reset_pv(rootPv);
    ss[0].pv = &rootPv;
}

// Reset high level search data and stats. Call this function at the beginning
// of Search::search().
void Search::search_reset()
{
    alphabeta_reset();
    plyMax = DEPTH_ZERO;
    nodeCnt = 0;
    update_time_limit();
    time.reset();
    rootBests.clear();
}

// Update pv by adding current move only
void Search::update_pv(Pv *pv, Move move)
{
    (*pv)[0] = move;
    (*pv)[1] = MOVE_NONE;
}

// Update pv by adding current move and appending child pv
void Search::update_pv(Pv *pv, Move move, const Pv *childPv)
{
    (*pv)[0] = move;

    auto i = 0;
    while ((*childPv)[i++] != MOVE_NONE)
        (*pv)[i] = (*childPv)[i - 1];

    (*pv)[i] = MOVE_NONE;
}

// Search::search() is the highest level search function. It is called by the
// protocol functions to return a best move for the current board.
Move Search::search(Board &bd)
{
    MoveGen mg;
    RootExtMove rem;
    ExtMove em;
    int offset;
    bool skipSearch = false;

    search_reset();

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
        em = mg.generate<WLD>(bd);
        rem.score = em.score;
        rem.depth = Depth(offset);
        update_pv(&rem.pv, em.move);
        skipSearch = true;
    }

    // Check for unique move 
    if (!skipSearch)
    {
        em = mg.generate<DEFAULT>(bd);
        if (mg.size() == 1)
        {
            rem.score = SCORE_ZERO;
            rem.depth = ONE_PLY;
            update_pv(&rem.pv, em.move);
            skipSearch = true;
        }
    }

    if (skipSearch)
    {
        rootBests.emplace_back(rem);
        print_message();
        return rootBests.crbegin()->pv[0];
    }

    // Start searching!
    iterative(bd);

#if 0
    // Branch number stat
    int cnt = 1;
    mg.generate<DEFAULT>(bd);

    while (mg.next_move().move != rootBests.crbegin()->pv[0]);
        ++cnt;

    std::cout << "MESSAGE " << cnt << std::endl;
#endif

#if 0
    // Futility margin stat
    Score s = rootBests.crbegin()->score;
    Score ev = bd.evaluate();

    if (   -SCORE_WIN_THRE < s && s < SCORE_WIN_THRE
        && -SCORE_WIN_THRE < ev && ev < SCORE_WIN_THRE
        && ev >= s)
        std::cout << "MESSAGE " << ev - s << std::endl;
#endif

#if 0
    // Razoring margin stat
    Score s = rootBests.crbegin()->score;
    Score ev = bd.evaluate();

    if (   -SCORE_WIN_THRE < s && s < SCORE_WIN_THRE
        && -SCORE_WIN_THRE < ev && ev < SCORE_WIN_THRE
        && ev <= s)
        std::cout << "MESSAGE " << s - ev << std::endl;
#endif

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
    Depth depth = DEPTH_ITERATIVE_MIN;
    bool stopSearch = false;
    bool validResult = true;

    while (true)
    {
        alphabeta_reset();
        score = alphabeta<PV>(bd, -SCORE_INF, SCORE_INF, depth, false);
        rem.init(score, depth, rootPv);

        // Have not fully searched any child at the root node. Abort and stop.
        if (terminate && is_empty(rootPv))
            validResult = false;

        // Have exceeded the time limit, not enough time remaining for the next
        // search, or have found the winning or losing move. Stop the iteration.
        if (   terminate
            || time.elapsed() > timeLimit * ITERATIVE_BREAK_PCT
            || abs(rem.score) > SCORE_WIN_THRE)
            stopSearch = true;

        // Entries in rootBests should be valid and meaningful
        if (validResult)
        {
            assert(is_ok(rem.pv[0]));
            assert(is_ok(rem.score));

            rootBests.emplace_back(rem);
        }

        if (ITERATIVE_MESSAGE)
            print_message();

        if (!stopSearch && depth < DEPTH_ITERATIVE_MAX)
            ++depth;
        else
        {
            if (!ITERATIVE_MESSAGE)
                print_message();
            break;
        }
    }

    assert(rootBests.size() > 0);
}

// Search::alphabeta() is the search function for both PV and non-PV nodes
template <NodeType NT>
Score Search::alphabeta(Board &bd, Score alpha, Score beta, Depth depth, bool cutNode)
{
    // Check terminate
    if (terminate)
        return ply & 1 ? SCORE_WIN : -SCORE_WIN;

    // Check timeout
    if (time.elapsed() > timeLimit)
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

    // Return static evaluation when depth reaches zero or max depth
    if (depth <= DEPTH_ZERO || ply >= DEPTH_MAX)
        return bd.evaluate();

    ExtMove em;
    Move bestMove, ttMove;
    Score score, bestScore, ttScore, staticScore;
    Depth extension, newDepth;
    Pv childPv;
    TTEntry *tte;
    Bound bound;
    int moveCnt;
    bool defendB4, quietBoard, quietMove, ttHit, improving, doFullDepthSearch;

    // Initialization
    bestMove = MOVE_NONE;
    bestScore = -SCORE_INF;
    reset_pv(childPv);
    tte = nullptr;
    moveCnt = 0;
    defendB4 = bd.query(bd.oppoToMove, B4) > 0;
    quietBoard = bd.is_quiet();

    // Transposition table lookup
    ttHit = TT.probe(tte, bd.key);
    ttMove = rootNode && !rootBests.empty() ? rootBests.crbegin()->pv[0]
           : ttHit                          ? tte->move() : MOVE_NONE;
    ttScore = rootNode && !rootBests.empty() ? rootBests.crbegin()->score
            : ttHit                          ? score_from_tt(tte->score(), ply) : SCORE_NONE;

    // At non-PV nodes we check for an early TT cutoff
    if (   !PvNode
        &&  ttHit
        &&  tte->depth() >= depth
        && (ttScore >= beta ? (tte->bound() & BOUND_LOWER)
                            : (tte->bound() & BOUND_UPPER)))
        return ttScore;

    // Static evaluation
    staticScore = bd.evaluate();

    // Check if the score in TT is more accurate
    if (    ttHit 
        && (tte->bound() & (ttScore > staticScore ? BOUND_LOWER : BOUND_UPPER)))
        staticScore = ttScore;

    // Save static score for extension and reduction
    ss[ply].staticScore = staticScore;
    improving = ply >= 2 ? staticScore >= ss[ply - 2].staticScore : false;

    // Skip to the loop if opponent has B4
    if (defendB4)
        goto moves_loop;

    // Extended Razoring
    if (   !rootNode
        &&  depth <= MAX_RAZORING_DEPTH
        &&  staticScore + RazoringMargin[depth] <= alpha)
        return staticScore;

    // Extended futility pruning
    if (   !rootNode
        &&  depth <= MAX_FUTILITY_DEPTH
        &&  staticScore - FutilityMargin[depth] >= beta)
        return staticScore;
/*
    // Null move pruning
    if (   !PvNode
        &&  quietBoard
        &&  depth >= 6 * ONE_PLY
        &&  bd.can_do_null_move()
        &&  staticScore >= beta)
    {
        bd.do_null_move();

        Score nullScore = -alphabeta<NonPV>(bd, -beta, -beta + 1, depth - 3, !cutNode);

        bd.undo_null_move();

        if (nullScore >= beta)
            return nullScore > SCORE_WIN_THRE ? beta : nullScore;
    }
*/
    // Internal iterative deepening
    if (   !ttMove
        &&  depth >= MIN_IID_DEPTH)
    {
        alphabeta<NT>(bd, alpha, beta, depth - 7 * ONE_PLY, cutNode);

        ttHit = TT.probe(tte, bd.key);
        ttMove = ttHit ? tte->move() : MOVE_NONE;
        ttScore = ttHit ? score_from_tt(tte->score(), ply) : SCORE_NONE;
    }

moves_loop:

    // Generate moves
    MoveGen mg(ttMove);
    mg.generate<DEFAULT>(bd);

    // Loop through all moves until no moves remain or a beta cutoff occurs
    while ((em = mg.next_move()).move != MOVE_NONE)
    {
        // Move count based pruning
        if (   ++moveCnt > FutilityMoveCount[depth]    // This is actually meaningless
            &&   em.score < MoveCountPruningThre)
            break;

        quietMove = bd.is_quiet(em.move);

        // Calculate extension
        extension = DEPTH_ZERO;

        // Extend one ply when opponent has B4
        if (defendB4)
            extension = ONE_PLY;

        // Calculate new depth for this move
        newDepth = depth - ONE_PLY + extension;

        assert(newDepth >= DEPTH_ZERO);

        ss[++ply].pv = &childPv;

        // Fast evaluate if child node is leaf and both board and move are quiet
        if (newDepth == DEPTH_ZERO && quietBoard && quietMove) 
        {
            // Update search stats
            plyMax = std::max(ply, plyMax);
            ++nodeCnt;

            score = -bd.evaluate(em.move);
        }
        else
        {
            bd.do_move(em.move);

            // LMR Search. Moves will be re-searched at full depth if fail high.
            if (depth >= MIN_LMR_DEPTH && moveCnt > 1)
            {
                Depth r = Reduction[PvNode][improving][depth][moveCnt];

                if (quietMove)
                {
                    // Decrease reduction for exact PV nodes
                    if (PvNode && ttHit && tte->bound() == BOUND_EXACT)
                        r -= ONE_PLY;

                    // Increase reduction for cut nodes
                    if (cutNode)
                        r += 2 * ONE_PLY;
                }

                // Calculate reduced depth
                Depth d = std::max(newDepth - std::max(r, DEPTH_ZERO), ONE_PLY);

                score = -alphabeta<NonPV>(bd, -alpha - 1, -alpha, d, true);

                doFullDepthSearch = score > alpha && d != newDepth;
            }
            else 
                doFullDepthSearch = !PvNode || moveCnt > 1;

            // Full depth search when LMR is skipped or fails high
            if (doFullDepthSearch)
                score = -alphabeta<NonPV>(bd, -alpha - 1, -alpha, newDepth, !cutNode);

            // For PV nodes only, do a full PV search on the first move or after a fail
            // high (in the latter case search only if value < beta), otherwise let the
            // parent node fail low with value <= alpha and try another move.
            if (PvNode && (moveCnt == 1 || (score > alpha && (rootNode || score < beta))))
                score = -alphabeta<PV>(bd, -beta, -alpha, newDepth, false);

            bd.undo_move();
        }

        --ply;

        // If terminate is set, return directly
        if (terminate)
            return bestScore;

        // Alpha-beta pruning and update pv
        if (score > bestScore)
        {
            bestScore = score;

            if (bestScore > alpha)
            {
                bestMove = em.move;

                if (PvNode)
                    update_pv(ss[ply].pv, em.move, ss[ply + 1].pv);

                if (PvNode && score < beta)
                    alpha = score;
                
                else
                    break;
            }
        }
    }

    // Store result in transposition table
    bound = bestScore >= beta     ? BOUND_LOWER
          : bestMove != MOVE_NONE ? BOUND_EXACT : BOUND_UPPER;

    tte->save(bd.key, bestMove, score_to_tt(bestScore, ply), bound, depth);

    assert(is_ok(bestScore));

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

    std::cout << "MESSAGE";

    std::cout << " dep " << rem.depth << "-" << std::max(plyMax, rem.depth);

      rem.score >  SCORE_WIN_THRE ? std::cout << " ev " << "+V" << SCORE_WIN - rem.score
    : rem.score < -SCORE_WIN_THRE ? std::cout << " ev " << "-V" << SCORE_WIN + rem.score
                                  : std::cout << " ev " << rem.score;

      nodeCnt >= 1000000000000 ? std::cout << " n " << (nodeCnt + 1) / 1000000000000 << "t"
    : nodeCnt >= 1000000000    ? std::cout << " n " << (nodeCnt + 1) / 1000000000 << "g"
    : nodeCnt >= 1000000       ? std::cout << " n " << (nodeCnt + 1) / 1000000 << "m"
    : nodeCnt >= 1000          ? std::cout << " n " << (nodeCnt + 1) / 1000 << "k"
                               : std::cout << " n " <<  nodeCnt + 1;

    if (TIME_VARIANT_MESSAGE)
    {
        std::cout << " n/ms " << (nodeCnt + 1) / (time.elapsed() + 1);  // add one to ensure positive
        std::cout << " tm " << time.elapsed() + 1;
    }

    if (!is_empty(rem.pv))
    {
        std::cout << " pv";
        for (auto i = 0; rem.pv[i] != MOVE_NONE; ++i)
        {
            assert(is_ok(rem.pv[i]));
            std::cout << " " << rem.pv[i];
        }
    }

    std::cout << std::endl;
}
