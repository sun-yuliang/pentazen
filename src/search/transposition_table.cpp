#include "search/transposition_table.h"

#include "search/search_types.h"

#include <algorithm>
#include <cassert>
#include <limits>
#include <stdexcept>

#ifdef _MSC_VER
    #include <intrin.h>
#endif

namespace PentaZen {
namespace {

static_assert(SCORE_INF + MAX_PLY <= std::numeric_limits<std::int16_t>::max());
static_assert(MAX_PLY <= std::numeric_limits<std::int8_t>::max());

/// A forced score encodes distance from the root. Store it relative to the
/// position and reverse the shift on a probe from a possibly different ply.
constexpr Score shift_distance(Score score, int ply) noexcept {
    if (score > SCORE_WIN_THRESHOLD)
        return score + ply;
    if (score < -SCORE_WIN_THRESHOLD)
        return score - ply;
    return score;
}

}  // namespace

bool TTEntry::can_cutoff(int requestedDepth, Score beta) const noexcept {
    if (score > SCORE_WIN_THRESHOLD && supports(Bound::Lower))
        return true;
    return depth >= requestedDepth && supports(score >= beta ? Bound::Lower : Bound::Upper);
}

std::size_t TranspositionTable::index(ZobristKey key) const noexcept {
    // Use the high half of the product for non-power-of-two table sizes.
#if defined(_MSC_VER) && defined(_M_X64)
    return __umulh(key, count_);
#elif defined(__SIZEOF_INT128__)
    return static_cast<std::size_t>((static_cast<__uint128_t>(key) * count_) >> 64);
#else
    const auto low = static_cast<std::uint64_t>(static_cast<std::uint32_t>(key));
    return static_cast<std::size_t>(((key >> 32) * count_ + ((low * count_) >> 32)) >> 32);
#endif
}

void TranspositionTable::prefetch(ZobristKey key) const noexcept {
#if defined(_MSC_VER) && defined(_M_X64)
    _mm_prefetch(reinterpret_cast<const char*>(&clusters_[index(key)]), _MM_HINT_T0);
#elif defined(__GNUC__)
    __builtin_prefetch(&clusters_[index(key)]);
#else
    static_cast<void>(key);
#endif
}

void TranspositionTable::resize(std::size_t megabytes) {
    if (!megabytes || megabytes > MAX_MIB)
        throw std::invalid_argument("hash size outside 1..4096 MiB");
    constexpr auto CLUSTERS_PER_MIB = 1024 * 1024 / sizeof(Cluster);
    const auto     count            = megabytes * CLUSTERS_PER_MIB;
    if (count == count_)
        return;
    clusters_   = std::make_unique<Cluster[]>(count);
    count_      = count;
    generation_ = 0;
}

void TranspositionTable::clear() noexcept {
    std::fill_n(clusters_.get(), count_, Cluster{});
    generation_ = 0;
}

std::size_t TranspositionTable::replacement(const Cluster& cluster,
                                            std::uint32_t  tag) const noexcept {
    const auto value = [this](const Value& item) {
        // Age wraps every 32 turns. One generation costs eight plies.
        const auto age = (generation_ - (item.flags & GENERATION_MASK)) & GENERATION_MASK;
        return item.depth - static_cast<int>(age);
    };
    std::size_t best = 0;
    for (std::size_t i = 0; i < SLOTS; ++i)
    {
        if (!cluster.entries[i].depth || cluster.tags[i] == tag)
            return i;
        if (value(cluster.entries[i]) < value(cluster.entries[best]))
            best = i;
    }
    return best;
}

std::optional<TTEntry> TranspositionTable::probe(ZobristKey key, int ply) {
    const auto      bucket = index(key);
    const auto      tag    = static_cast<std::uint32_t>(key);
    std::lock_guard lock(locks_[bucket % STRIPE_COUNT]);
    auto&           cluster = clusters_[bucket];
    for (std::size_t i = 0; i < SLOTS; ++i)
    {
        auto& item = cluster.entries[i];
        if (!item.depth || cluster.tags[i] != tag)
            continue;

        const auto bound = static_cast<Bound>(item.flags & BOUND_MASK);
        item.flags       = static_cast<std::uint8_t>(generation_ | (item.flags & ~GENERATION_MASK));
        return TTEntry{item.move, shift_distance(item.score, -ply), bound, item.depth};
    }
    return std::nullopt;
}

void TranspositionTable::save(ZobristKey key, const TTEntry& entry, int ply) {
    assert(entry.depth > 0 && entry.depth <= MAX_PLY);
    const auto      bucket = index(key);
    const auto      tag    = static_cast<std::uint32_t>(key);
    std::lock_guard lock(locks_[bucket % STRIPE_COUNT]);
    auto&           cluster = clusters_[bucket];
    const auto      slot    = replacement(cluster, tag);
    auto&           item    = cluster.entries[slot];
    const bool      same    = cluster.tags[slot] == tag;

    // A shallow search can improve the move hint without replacing a deep bound.
    if (entry.move.valid() || !same)
        item.move = entry.move;
    if (!same || entry.bound == Bound::Exact || entry.depth > item.depth - 4)
    {
        cluster.tags[slot] = tag;
        item.score         = static_cast<std::int16_t>(shift_distance(entry.score, ply));
        item.flags = static_cast<std::uint8_t>(generation_ | static_cast<unsigned>(entry.bound));
        item.depth = static_cast<std::int8_t>(entry.depth);
    }
}

}  // namespace PentaZen
