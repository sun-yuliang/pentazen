#include "search/transposition_table.h"

#include <stdexcept>

#ifdef _MSC_VER
    #include <intrin.h>
#endif

namespace PentaZen {

size_t TranspositionTable::index(ZobristKey key) const {
    // High half of a 64-bit product maps uniformly even for non-power-of-two sizes.
#if defined(_MSC_VER) && defined(_M_X64)
    return __umulh(key, count_);
#elif defined(__SIZEOF_INT128__)
    return static_cast<size_t>((__uint128_t(key) * count_) >> 64);
#else
    const uint64_t low = (uint64_t(uint32_t(key)) * count_) >> 32;
    return ((key >> 32) * count_ + low) >> 32;
#endif
}

void TranspositionTable::prefetch(ZobristKey key) const {
#if defined(_MSC_VER) && defined(_M_X64)
    _mm_prefetch(reinterpret_cast<const char*>(&clusters_[index(key)]), _MM_HINT_T0);
#elif defined(__GNUC__)
    __builtin_prefetch(&clusters_[index(key)]);
#else
    (void)key;
#endif
}

void TranspositionTable::resize(size_t megabytes) {
    if (!megabytes || megabytes > 4096)
        throw std::invalid_argument("hash size outside 1..4096 MiB");
    const auto count = megabytes * 1024 * 1024 / sizeof(Cluster);
    if (count == count_)
        return;
    clusters_   = std::make_unique<Cluster[]>(count);
    count_      = count;
    generation_ = 0;
}

// The controller only resizes or clears a table after joining every worker.
void TranspositionTable::clear() {
    std::fill_n(clusters_.get(), count_, Cluster{});
    generation_ = 0;
}

int TranspositionTable::replacement(const Cluster& cluster, uint32_t tag) const {
    auto value = [&](int i) {
        const auto& item = cluster.entries[i];
        const int   age  = (generation_ - (item.flags & 0xf8)) & 0xf8;
        return item.depth - age;
    };
    int best = 0;
    for (int i = 0; i < 3; ++i)
    {
        if (!cluster.entries[i].depth || cluster.keys[i] == tag)
            return i;
        if (value(i) < value(best))
            best = i;
    }
    return best;
}

std::optional<TTEntry> TranspositionTable::probe(ZobristKey key) {
    const auto      bucket = index(key);
    const auto      tag    = uint32_t(key);
    std::lock_guard lock(locks_[bucket % StripeCount]);
    auto&           cluster = clusters_[bucket];
    for (int i = 0; i < 3; ++i)
    {
        auto& item = cluster.entries[i];
        if (item.depth && cluster.keys[i] == tag)
        {
            item.flags = uint8_t(generation_ | (item.flags & 7));
            return TTEntry{tag, item.move, item.score, item.flags, item.depth};
        }
    }
    return std::nullopt;
}

void TranspositionTable::save(ZobristKey key, Move move, Score score, Bound bound, Depth depth) {
    const auto      bucket = index(key);
    const auto      tag    = uint32_t(key);
    std::lock_guard lock(locks_[bucket % StripeCount]);
    auto&           cluster = clusters_[bucket];
    const int       slot    = replacement(cluster, tag);
    auto&           item    = cluster.entries[slot];
    const bool      same    = cluster.keys[slot] == tag;
    if (move || !same)
        item.move = move;
    if (!same || bound == BOUND_EXACT || depth > item.depth - 4)
    {
        cluster.keys[slot] = tag;
        item.score         = score;
        item.flags         = uint8_t(generation_ | bound);
        item.depth         = int8_t(depth);
    }
}

}  // namespace PentaZen
