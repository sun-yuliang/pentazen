#pragma once

#include "core/types.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <mutex>
#include <optional>

namespace PentaZen {

enum class Bound : std::uint8_t {
    Upper = 1,
    Lower = 2,
    Exact = 3,
};

/// A probe returns a copy with the score relative to the caller's root.
struct TTEntry {
    Move  move;
    Score score;
    Bound bound;
    int   depth;

    [[nodiscard]] bool supports(Bound required) const noexcept {
        return bound == Bound::Exact || bound == required;
    }
    [[nodiscard]] bool can_cutoff(int requestedDepth, Score beta) const noexcept;
};

class TranspositionTable {
public:
    static constexpr std::size_t DEFAULT_MIB = BOARD_SIDE == 15 ? 256 : 128;
    static constexpr std::size_t MAX_MIB     = 4096;

    explicit TranspositionTable(std::size_t megabytes) { resize(megabytes); }

    /// Only the coordinator may change the allocation or generation between turns.
    void resize(std::size_t megabytes);
    void clear() noexcept;
    void new_search() noexcept { generation_ += GENERATION_STEP; }

    /// Probes and stores hold one stripe lock. No slot reference escapes the lock.
    [[nodiscard]] std::optional<TTEntry> probe(ZobristKey key, int ply = 0);
    void                                 save(ZobristKey key, const TTEntry& entry, int ply = 0);
    void                                 prefetch(ZobristKey key) const noexcept;

private:
    static constexpr std::size_t STRIPE_COUNT    = 4096;
    static constexpr std::size_t SLOTS           = 3;
    static constexpr unsigned    GENERATION_STEP = 8;
    static constexpr unsigned    GENERATION_MASK = 0xf8;
    static constexpr unsigned    BOUND_MASK      = 3;

    struct Value {
        Move         move;
        std::int16_t score;
        std::uint8_t flags;
        std::int8_t  depth;
    };

    // Separate the 32-bit tags to keep all three values naturally aligned.
    struct alignas(32) Cluster {
        std::array<std::uint32_t, SLOTS> tags;
        std::array<Value, SLOTS>         entries;
    };
    static_assert(sizeof(Value) == 6 && sizeof(Cluster) == 32);
    static_assert(offsetof(Cluster, entries) == 12);

    [[nodiscard]] std::size_t index(ZobristKey key) const noexcept;
    [[nodiscard]] std::size_t replacement(const Cluster& cluster, std::uint32_t tag) const noexcept;

    std::array<std::mutex, STRIPE_COUNT> locks_;
    std::unique_ptr<Cluster[]>           clusters_;
    std::size_t                          count_      = 0;
    std::uint8_t                         generation_ = 0;
};

}  // namespace PentaZen
