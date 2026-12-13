#include "search/search.h"

#include "search/move_picker.h"
#include "search/worker_pool.h"

#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <cstdint>

namespace PentaZen {
namespace {

constexpr Score         LATE_MOVE_THRESHOLD = 12;
constexpr std::uint64_t CLOCK_INTERVAL      = 512;

// Helpers skip alternating blocks of depths. Keep the original schedule
// so adjacent workers populate different frontiers of the shared table.
struct Schedule {
    int block;
    int phase;
};

constexpr std::array<Schedule, 20> SCHEDULES{{
    {1, 0}, {1, 1}, {2, 0}, {2, 1}, {2, 2}, {2, 3}, {3, 0}, {3, 1}, {3, 2}, {3, 3},
    {3, 4}, {3, 5}, {4, 0}, {4, 1}, {4, 2}, {4, 3}, {4, 4}, {4, 5}, {4, 6}, {4, 7},
}};

bool skip_iteration(std::size_t index, int depth) noexcept {
    if (!index)
        return false;
    const auto [block, phase] = SCHEDULES[(index - 1) % SCHEDULES.size()];
    return ((depth + phase) / block) % 2 != 0;
}

struct PruningTables {
    std::array<int, MAX_PLY + 1>                              tacticalLimit{};
    std::array<int, MAX_PLY + 1>                              quietLimit{};
    std::array<std::array<int, BOARD_CELLS + 1>, MAX_PLY + 1> reduction{};

    PruningTables() {
        for (int depth = 1; depth <= MAX_PLY; ++depth)
        {
            const double root    = std::sqrt(depth);
            tacticalLimit[depth] = std::min(static_cast<int>(std::round(5 * root - 2)), 8);
            quietLimit[depth]    = std::min(static_cast<int>(std::round(15 * root - 12)), 32);
            for (int number = 1; number <= BOARD_CELLS; ++number)
            {
                const double value       = std::log(depth) * std::log(number) / 2.0;
                reduction[depth][number] = static_cast<int>(std::round(value));
            }
        }
    }
};

const PruningTables PRUNING;

}  // namespace

SearchWorker::SearchWorker(WorkerPool& pool, std::size_t index) :
    pool_(pool),
    index_(index) {}

void SearchWorker::clear_history() noexcept {
    killers_.fill({});
    counterMoves_.fill({});
}

void SearchWorker::update_history(int ply, Move move) noexcept {
    if (!move.valid())
        return;
    auto& killers = killers_[ply];
    if (killers[0] != move)
        killers = {move, killers[0]};
    if (!board_.is_empty())
        counterMoves_[board_.last_move().index()] = move;
}

void SearchWorker::reset_search() noexcept {
    maxPly_   = 0;
    nodes_    = 0;
    previous_ = {};
}

void SearchWorker::visit(int ply) noexcept {
    if (ply > max_ply())
        maxPly_.store(ply, std::memory_order_relaxed);
    nodes_.fetch_add(1, std::memory_order_relaxed);
}

Score SearchWorker::forced_score(int ply) const noexcept {
    const auto [result, distance] = board_.forced_outcome();
    if (result == Outcome::Ongoing)
        return SCORE_NONE;
    if (result == Outcome::Draw)
        return 0;
    const Score score = SCORE_WIN - ply - distance;
    return result == win_for(board_.side_to_move()) ? score : -score;
}

void SearchWorker::search() {
    for (int depth = 1; depth <= MAX_ITERATION_DEPTH && !pool_.stopping_; ++depth)
    {
        if (skip_iteration(index_, depth))
            continue;

        PrincipalVariation pv;
        const Score        score = alpha_beta<true>({-SCORE_INF, SCORE_INF}, {0, depth, false}, pv);
        if (!pv.first().valid() || std::abs(score) >= SCORE_INF)
            break;

        const bool changed = previous_.pv.first() != pv.first();
        previous_          = {score, depth, pv};
        pool_.publish(previous_);
        if (is_decisive(score) && (!pool_.analysis || depth >= SCORE_WIN - std::abs(score)))
        {
            pool_.stopping_ = true;
            break;
        }
        if (index_ == 0)
        {
            const auto budget = pool_.timer_.adjust(changed, depth);
            pool_.deadline_   = budget;
            if (pool_.timer_.elapsed() * 10 > budget * 7)
                break;
        }
    }
}

// Later moves start with a one-point window. A promising reduced search
// earns a full-depth probe before we consider rebuilding the principal line.
template<bool Principal>
Score SearchWorker::search_child(Window              window,
                                 Node                parent,
                                 int                 childDepth,
                                 int                 number,
                                 PrincipalVariation& pv) {
    const auto [alpha, beta] = window;
    const int    ply         = parent.ply + 1;
    const Window probe{-alpha - 1, -alpha};
    const Node   child{ply, childDepth, parent.cautious};
    Score        score     = -SCORE_INF;
    bool         fullDepth = !Principal || number > 1;
    if (parent.depth >= 3 && number > 1)
    {
        const int reduction =
            std::max(0, PRUNING.reduction[parent.depth][number] - (Principal ? 1 : 0));
        const int reducedDepth = std::clamp(childDepth - reduction, 1, childDepth);
        score     = -alpha_beta<false>(probe, {ply, reducedDepth, parent.cautious}, pv);
        fullDepth = score > alpha && reducedDepth != childDepth;
    }
    if (fullDepth)
        score = -alpha_beta<false>(probe, child, pv);

    if constexpr (Principal)
    {
        if (number == 1 || (score > alpha && (parent.ply == 0 || score < beta)))
            score = -alpha_beta<true>({-beta, -alpha}, child, pv);

        // Verify forced wins with less aggressive move-count pruning.
        if (ply >= 2 && !parent.cautious && score > SCORE_WIN_THRESHOLD)
        {
            const Node       cautious{ply, childDepth, true};
            constexpr Window VERIFY{-SCORE_WIN_THRESHOLD, -SCORE_WIN_THRESHOLD + 1};
            if (-alpha_beta<true>(VERIFY, cautious, pv) < SCORE_WIN_THRESHOLD)
                score = -alpha_beta<true>({-beta, -alpha}, cautious, pv);
        }
    }
    return score;
}

template<bool Principal>
Score SearchWorker::alpha_beta(Window window, Node node, PrincipalVariation& pv) {
    const auto [ply, depth, cautious] = node;
    if (pool_.stopping_)
        return ply % 2 ? SCORE_WIN : -SCORE_WIN;

    if (nodes() % CLOCK_INTERVAL == CLOCK_INTERVAL - 1 && pool_.timer_.elapsed() > pool_.deadline_)
        pool_.stopping_ = true;
    visit(ply);

    if (const Score score = forced_score(ply); score != SCORE_NONE)
        return score;

    // A win in fewer moves outranks a slower win. No child can improve
    // beyond the shortest possible remaining distance.
    auto [alpha, beta] = window;
    const bool root    = ply == 0;
    if (!root)
    {
        alpha = std::max(-SCORE_WIN + ply, alpha);
        beta  = std::min(SCORE_WIN - ply - 1, beta);
        if (alpha >= beta)
            return alpha;
    }

    Score estimate = board_.evaluate();
    if (depth <= 0 || ply >= MAX_PLY)
    {
        if (estimate < beta && board_.count(board_.side_to_move(), B3))
        {
            const Score score =
                vcf(std::min(ply * 2, MAX_PLY), ply, true, Principal ? &pv : nullptr);
            if (score > SCORE_WIN_THRESHOLD)
                return score;
        }
        return estimate;
    }

    assert(-SCORE_INF <= alpha && alpha < beta && beta <= SCORE_INF);
    assert(Principal || alpha == beta - 1);
    assert(depth <= MAX_PLY && ply >= 0);

    const auto key         = board_.hash();
    const bool defendFour  = board_.count(board_.other_side(), B4) > 0;
    const auto entry       = pool_.table_.probe(key, ply);
    const bool usePrevious = root && previous_.depth > 0;
    Move       hint        = usePrevious ? previous_.pv.first() : entry ? entry->move : Move{};
    killers_[ply + 2]      = {};

    if constexpr (!Principal)
    {
        if (entry && entry->can_cutoff(depth, beta))
        {
            if (entry->score >= beta)
                update_history(ply, hint);
            return entry->score;
        }
    }

    // An immediate block takes priority over static pruning.
    if (!defendFour)
    {
        if (entry)
        {
            const Score cached = usePrevious ? previous_.score : entry->score;
            if (entry->supports(cached > estimate ? Bound::Lower : Bound::Upper))
                estimate = cached;
        }
        const Score margin = 45 * depth;
        if (!root && depth < 5 && estimate + margin <= alpha)
            return alpha_beta<Principal>({alpha, beta}, {ply, 0, cautious}, pv);
        if (!root && depth < 7 && estimate - margin >= beta && estimate < SCORE_WIN_THRESHOLD)
            return estimate;

        // A shallower search may supply an ordering hint for a deep cache miss.
        if (depth >= 7 && !hint.valid())
        {
            alpha_beta<Principal>({alpha, beta}, {ply, depth / 2, cautious}, pv);
            if (const auto result = pool_.table_.probe(key, ply))
                hint = result->move;
        }
    }

    const Move counter = board_.is_empty() ? Move{} : counterMoves_[board_.last_move().index()];
    MovePicker moves(board_, ply, {hint, killers_[ply], counter});
    const int  limit = board_.is_quiet() ? PRUNING.quietLimit[depth] : PRUNING.tacticalLimit[depth];
    const int  childDepth = defendFour ? depth : depth - 1;
    Score      bestScore  = -SCORE_INF;
    Move       bestMove;
    PrincipalVariation childPv;
    for (int number = 1;; ++number)
    {
        const auto [move, priority] = moves.next_move();
        if (!move.valid())
            break;
        if (number > limit && ((!cautious && ply >= 2) || priority < LATE_MOVE_THRESHOLD))
            break;

        pool_.table_.prefetch(board_.key_after(move));
        childPv.clear();
        Score score;
        {
            const ScopedMove child(board_, move);
            score = search_child<Principal>({alpha, beta}, node, childDepth, number, childPv);
        }
        if (pool_.stopping_)
            return bestScore;
        if (score <= bestScore)
            continue;
        bestScore = score;
        if (score <= alpha)
            continue;

        bestMove = move;
        if constexpr (Principal)
        {
            if (!root || score < beta)
                pv.prepend(move, childPv);
            if (score < beta)
            {
                alpha = score;
                continue;
            }
        }
        assert(score >= beta);
        break;
    }

    // Never cache a partially searched subtree.
    if (pool_.stopping_)
        return bestScore;
    if (bestMove.valid())
        update_history(ply, bestMove);
    assert(std::abs(bestScore) < SCORE_INF);
    const Bound bound = bestScore >= beta             ? Bound::Lower
                      : Principal && bestMove.valid() ? Bound::Exact
                                                      : Bound::Upper;
    pool_.table_.save(key, {bestMove, bestScore, bound, depth}, ply);
    return bestScore;
}

}  // namespace PentaZen
