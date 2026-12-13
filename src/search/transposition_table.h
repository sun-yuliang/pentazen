#pragma once

#include "core/types.h"

#include <memory>
#include <mutex>
#include <optional>

namespace PentaZen {

struct TTEntry {
    uint32_t key;
    Move     move;
    Score    score;
    uint8_t  flags;
    int8_t   depth;

    Bound bound() const { return Bound(flags & 3); }
};

// Probes return a snapshot. A search never keeps a pointer to a slot that
// another worker can overwrite while the first one explores its children.
class TranspositionTable {
public:
    explicit TranspositionTable(size_t megabytes) { resize(megabytes); }
    void                   resize(size_t megabytes);
    void                   clear();
    void                   new_search() { generation_ += 8; }
    std::optional<TTEntry> probe(ZobristKey key);
    void                   save(ZobristKey key, Move move, Score score, Bound bound, Depth depth);
    void                   prefetch(ZobristKey key) const;

private:
    // Two 32-byte clusters fit a cache line. Keep the historical 32-bit key
    // and three replacement candidates without unaligned packed objects.
    struct alignas(32) Cluster {
        uint32_t keys[3];
        struct Value {
            Move    move;
            Score   score;
            uint8_t flags;
            int8_t  depth;
        } entries[3];
    };
    static_assert(sizeof(Cluster) == 32);
    size_t                              index(ZobristKey key) const;
    int                                 replacement(const Cluster& cluster, uint32_t tag) const;
    static constexpr size_t             StripeCount = 4096;
    std::array<std::mutex, StripeCount> locks_;
    std::unique_ptr<Cluster[]>          clusters_;
    size_t                              count_      = 0;
    uint8_t                             generation_ = 0;
};

}  // namespace PentaZen
