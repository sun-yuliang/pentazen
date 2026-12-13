#include "search/search.h"

#include "search/move_picker.h"
#include "search/transposition_table.h"
#include "search/worker_pool.h"

#include <cmath>

namespace PentaZen {
namespace {

// Sizes and phases of the skip-blocks, used for distributing search depths across the threads
constexpr int SkipSize[20]  = {1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 4, 4, 4, 4, 4, 4, 4, 4};
constexpr int SkipPhase[20] = {0, 1, 0, 1, 2, 3, 0, 1, 2, 3, 4, 5, 0, 1, 2, 3, 4, 5, 6, 7};

int   FutilityMoveCount[2][DEPTH_NUM];         // [quiet][depth]
Depth Reduction[2][DEPTH_NUM][MOVE_SIZE + 1];  // [pv][depth][moveCnt]

constexpr Score futility_margin(Depth d) {
    return Score(45 * int(d));
}

inline void reset_pv(Pv& pv) {
    pv[0] = MOVE_NONE;
}

inline Score score_to_tt(Score sc, Depth ply) {
    return sc > SCORE_WIN_THRESHOLD ? sc + ply : sc < -SCORE_WIN_THRESHOLD ? sc - ply : sc;
}

inline Score score_from_tt(Score sc, Depth ply) {
    return sc > SCORE_WIN_THRESHOLD ? sc - ply : sc < -SCORE_WIN_THRESHOLD ? sc + ply : sc;
}

// A principal variation is terminated by MOVE_NONE. At most two moves
// are prepended for a continuous-four step (threat and forced block).
void update_pv(Pv& pv, Move move, const Pv* continuation = nullptr, Move block = MOVE_NONE) {
    size_t count = 0;
    pv[count++]  = move;
    if (block)
        pv[count++] = block;
    if (continuation)
        for (Move child : *continuation)
        {
            if (!child)
                break;
            assert(count + 1 < pv.size());
            pv[count++] = child;
        }
    pv[count] = MOVE_NONE;
}

}  // namespace

// Initialize lookup tables. Call at startup.
void search_init() {
    for (auto i = 0; i != DEPTH_NUM; ++i)
    {
        FutilityMoveCount[0][i] = std::min(int(std::round(5 * std::sqrt(i) - 2)), 8);
        FutilityMoveCount[1][i] = std::min(int(std::round(15 * std::sqrt(i) - 12)), 32);
    }

    for (auto d = 1; d != DEPTH_NUM; ++d)
        for (auto mc = 1; mc <= MOVE_SIZE; ++mc)
        {
            double r = std::log(d) * std::log(mc) / 2.0;

            Reduction[NonPV][d][mc] = Depth(int(std::round(r)));
            Reduction[PV][d][mc]    = std::max(Reduction[NonPV][d][mc] - 1, DEPTH_ZERO);
        }
}

// Stagger helper depths so that the shared table sees different frontiers.
// Only a result with a concrete first move can be published.
void Worker::search() {
    for (; iterationDepth <= DEPTH_ITERATIVE_MAX && !pool.stopping; ++iterationDepth)
    {
        if (index != 0)
        {
            auto i = (index - 1) % std::size(SkipSize);
            if (((iterationDepth + SkipPhase[i]) / SkipSize[i]) % 2)
                continue;
        }
        ply = DEPTH_ZERO;
        reset_pv(rootPv);
        stack[0].pv       = &rootPv;
        const Score score = alphabeta<PV>(-SCORE_INF, SCORE_INF, iterationDepth, false);
        if (rootPv[0] == MOVE_NONE || !is_ok(score))
            break;
        const bool changed = previous.pv[0] != rootPv[0];
        previous           = {score, iterationDepth, rootPv};
        pool.publish(previous);
        if (std::abs(score) > SCORE_WIN_THRESHOLD
            && (!pool.analysis || iterationDepth >= int(SCORE_WIN) - std::abs(score)))
        {
            pool.stopping = true;
            break;
        }
        if (index == 0)
        {
            const auto budget = pool.timer.adjust(changed, iterationDepth);
            pool.deadline     = budget;
            if (pool.timer.elapsed() * 10 > budget * 7)
                break;
        }
    }
}

// Non-PV nodes use a one-point window to test whether a move beats alpha.
template<NodeType NT>
Score Worker::alphabeta(Score alpha, Score beta, Depth depth, bool cautious) {
    // Propagate cancellation without recording a partial subtree in the cache.
    if (pool.stopping)
        return ply & 1u ? SCORE_WIN : -SCORE_WIN;

    // Check the clock every 512 nodes.
    if ((nodeCnt.load(std::memory_order_relaxed) & 511u) == 511u
        && pool.timer.elapsed() > pool.deadline.load())
        pool.stopping = true;

    if (ply > plyMax.load(std::memory_order_relaxed))
        plyMax.store(ply, std::memory_order_relaxed);
    nodeCnt.fetch_add(1, std::memory_order_relaxed);

    constexpr bool PvNode   = NT == PV;
    const bool     rootNode = ply == 0;
    Piece          piece;
    int            offset;

    if ((piece = board.forced_outcome(offset)) != PIECE_NONE)
        return piece == board.side_to_move() ? SCORE_WIN - ply - offset
             : piece == board.other_side()   ? -SCORE_WIN + ply + offset
             : piece == PIECE_DRAW           ? SCORE_DRAW
                                             : SCORE_NONE;

    // A win in fewer moves outranks a slower win. Tighten the window to
    // the shortest possible remaining line before examining any child.
    if (!rootNode)
    {
        alpha = std::max(-SCORE_WIN + ply, alpha);
        beta  = std::min(SCORE_WIN - ply - 1, beta);
        if (alpha >= beta)
            return alpha;
    }

    // Static evaluation
    Score staticScore = board.evaluate();
    Score score       = staticScore;
    Depth vcfDepth    = Depth(std::min(int(ply) * 2, int(DEPTH_MAX)));

    // Return when depth reaches zero or ply reaches max depth
    if (depth <= DEPTH_ZERO || ply >= DEPTH_MAX)
    {
        // Try VCF to beat beta
        if (staticScore < beta && board.count(board.side_to_move(), B3) > 0
            && (score = vcf<NT>(vcfDepth, true)) > SCORE_WIN_THRESHOLD)
            return score;

        // Return static evaluation
        return staticScore;
    }

    assert(-SCORE_INF <= alpha && alpha < beta && beta <= SCORE_INF);
    assert(PvNode || alpha == beta - 1);
    assert(DEPTH_ZERO < depth && depth <= DEPTH_MAX);
    assert(DEPTH_ZERO <= ply && ply < DEPTH_MAX);

    const ZobristKey key         = board.hash();
    const bool       defendB4    = board.count(board.other_side(), B4) > 0;
    const bool       quietNode   = board.is_quiet();
    const auto       entry       = pool.table.probe(key);
    const bool       usePrevious = rootNode && previous.depth > DEPTH_ZERO;
    Move             ttMove      = usePrevious ? previous.pv[0] : entry ? entry->move : MOVE_NONE;
    const Score      ttScore     = usePrevious ? previous.score
                                 : entry       ? score_from_tt(entry->score, ply)
                                               : SCORE_NONE;
    stack[ply + 2].killers[0] = stack[ply + 2].killers[1] = MOVE_NONE;

    if constexpr (!PvNode)
        if (entry)
        {
            const Bound bound = entry->bound();
            const bool  win   = ttScore > SCORE_WIN_THRESHOLD && (bound & BOUND_LOWER);
            const bool  cutoff =
                entry->depth >= depth && (bound & (ttScore >= beta ? BOUND_LOWER : BOUND_UPPER));
            if (win || cutoff)
            {
                if (ttScore >= beta)
                    update_history(ttMove);
                return ttScore;
            }
        }

    // An immediate block takes priority over static pruning.
    if (!defendB4)
    {
        if (entry && (entry->bound() & (ttScore > staticScore ? BOUND_LOWER : BOUND_UPPER)))
            staticScore = ttScore;
        if (!rootNode && depth < 5 && staticScore + futility_margin(depth) <= alpha)
            return alphabeta<NT>(alpha, beta, DEPTH_ZERO, cautious);
        if (!rootNode && depth < 7 && staticScore - futility_margin(depth) >= beta
            && staticScore < SCORE_WIN_THRESHOLD)
            return staticScore;
        if (depth >= 7 && ttMove == MOVE_NONE)
        {
            alphabeta<NT>(alpha, beta, depth / 2, cautious);
            if (auto hint = pool.table.probe(key))
                ttMove = hint->move;
        }
    }

    const Move counter = board.is_empty() ? MOVE_NONE : counterMoves[board.last_move(1)];
    MovePicker moves(board, ttMove, ply, stack[ply].killers, counter);
    Score      bestScore = -SCORE_INF;
    Move       bestMove  = MOVE_NONE;
    int        moveCnt   = 0;
    ScoredMove candidate;
    Pv         childPv{};
    while ((candidate = moves.next_move()).move != MOVE_NONE)
    {
        assert(is_ok(candidate.move));

        ++moveCnt;

        const bool late = moveCnt > FutilityMoveCount[quietNode][depth];
        if (late && ((!cautious && ply >= 2) || candidate.score < SEE_THRESHOLD))
            break;
        pool.table.prefetch(board.key_after(candidate.move));
        const Depth newDepth = defendB4 ? depth : depth - 1;
        bool        doFullDepthSearch;
        reset_pv(childPv);

        stack[++ply].pv = &childPv;
        board.do_move(candidate.move);

        // Search late candidates at reduced depth first. A score above
        // alpha earns a second look at full depth.
        if (depth >= 3 && moveCnt > 1)
        {
            Depth r = Reduction[PvNode][depth][moveCnt];

            Depth d = std::clamp(newDepth - int(r), Depth(1), newDepth);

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
        if constexpr (PvNode)
        {
            if (moveCnt == 1 || (score > alpha && (rootNode || score < beta)))
                score = -alphabeta<PV>(-beta, -alpha, newDepth, cautious);

            // Verify a forced win with less aggressive move-count pruning.
            if (ply >= 2 && !cautious && score > SCORE_WIN_THRESHOLD)
            {
                Score s =
                    -alphabeta<PV>(-SCORE_WIN_THRESHOLD, -SCORE_WIN_THRESHOLD + 1, newDepth, true);

                // If fails low, do cautious re-search
                if (s < SCORE_WIN_THRESHOLD)
                    score = -alphabeta<PV>(-beta, -alpha, newDepth, true);
            }
        }
        board.undo_move();
        --ply;

        if (pool.stopping)
            return bestScore;

        // Alpha-beta pruning and pv update
        if (score > bestScore)
        {
            bestScore = score;

            if (score > alpha)
            {
                bestMove = candidate.move;

                if constexpr (PvNode)
                {
                    if (!rootNode || score < beta)
                    {
                        assert(stack[ply + 1].pv);
                        update_pv(*stack[ply].pv, candidate.move, stack[ply + 1].pv);
                    }
                    if (score < beta)
                    {
                        alpha = score;
                        continue;
                    }
                }
                assert(score >= beta);
                break;
            }
        }
    }

    if (pool.stopping)
        return bestScore;
    if (bestMove != MOVE_NONE)
        update_history(bestMove);

    Bound bound = bestScore >= beta               ? BOUND_LOWER
                : PvNode && bestMove != MOVE_NONE ? BOUND_EXACT
                                                  : BOUND_UPPER;
    pool.table.save(key, bestMove, score_to_tt(bestScore, ply), bound, depth);

    assert(is_ok(bestScore));

    return bestScore;
}

template<NodeType NT>
Score Worker::vcf(Depth depth, bool rootNode) {
    constexpr bool PvNode = NT == PV;
    Piece          piece;
    int            offset;

    if (pool.stopping)
        return SCORE_ZERO;
    if (!rootNode)
    {
        if (ply > plyMax.load(std::memory_order_relaxed))
            plyMax.store(ply, std::memory_order_relaxed);
        nodeCnt.fetch_add(1, std::memory_order_relaxed);

        if ((piece = board.forced_outcome(offset)) != PIECE_NONE)
            return piece == board.side_to_move() ? SCORE_WIN - ply - offset
                 : piece == board.other_side()   ? -SCORE_WIN + ply + offset
                 : piece == PIECE_DRAW           ? SCORE_DRAW
                                                 : SCORE_NONE;
    }

    // Return when depth reaches zero or ply reaches max depth
    if (depth <= DEPTH_ZERO || ply >= DEPTH_MAX)
        return SCORE_ZERO;

    assert(DEPTH_ZERO < depth && depth <= DEPTH_MAX);
    assert(DEPTH_ZERO <= ply && ply < DEPTH_MAX);

    ScoredMove candidate;
    Move       block;
    Score      score, bestScore;
    Pv         childPv;
    int        moveCnt;

    bestScore = -SCORE_INF;
    moveCnt   = 0;
    reset_pv(childPv);

    MovePicker moves(board);
    moves.generate_vcf(rootNode);

    // Loop through all moves until no moves remain or a win move is found
    while ((candidate = moves.next_move()).move != MOVE_NONE)
    {
        ++moveCnt;

        // Move count pruning
        if (!rootNode && moveCnt > 2)
            break;

        reset_pv(childPv);
        // Make the move to form B4
        ply += 2;
        stack[ply].pv = &childPv;
        board.do_move(candidate.move);

        // Check sudden win/lose/draw
        if ((piece = board.forced_outcome(offset)) != PIECE_NONE)
        {
            board.undo_move();
            ply -= 2;

            if (piece == board.side_to_move())
            {
                bestScore = SCORE_WIN - ply - offset;

                if constexpr (PvNode)
                    update_pv(*stack[ply].pv, candidate.move);
                break;
            }
            else
            {
                --moveCnt;
                continue;
            }
        }

        // Make the move to defend B4
        board.do_move(block = board.block_four());

        score = vcf<NT>(depth - 2, false);

        // Un-make two moves
        board.undo_move();
        board.undo_move();
        ply -= 2;

        // Break once a win move is found
        if (score > SCORE_WIN_THRESHOLD)
        {
            bestScore = score;

            if constexpr (PvNode)
            {
                assert(stack[ply + 2].pv);
                update_pv(*stack[ply].pv, candidate.move, stack[ply + 2].pv, block);
            }
            break;
        }
    }

    return bestScore;
}

}  // namespace PentaZen
