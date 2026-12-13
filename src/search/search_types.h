#pragma once

#include "core/types.h"

#include <algorithm>
#include <array>
#include <cassert>
#include <cstddef>
#include <span>

namespace PentaZen {

inline constexpr int   MAX_ITERATION_DEPTH = 100;
inline constexpr int   MAX_PLY             = 120;
inline constexpr Score SCORE_WIN           = 32000;
inline constexpr Score SCORE_INF           = SCORE_WIN + 1;
inline constexpr Score SCORE_NONE          = SCORE_INF + 1;
inline constexpr Score SCORE_WIN_THRESHOLD = SCORE_WIN - BOARD_CELLS - 1;
static_assert(MAX_ITERATION_DEPTH <= MAX_PLY && MAX_PLY + 2 < BOARD_CELLS);

[[nodiscard]] constexpr bool is_decisive(Score score) noexcept {
    return score > SCORE_WIN_THRESHOLD || score < -SCORE_WIN_THRESHOLD;
}

/// A line owns its moves. No pointer into a recursive caller survives a return.
class PrincipalVariation {
public:
    [[nodiscard]] Move first() const noexcept { return length_ ? moves_[0] : Move{}; }
    [[nodiscard]] std::span<const Move> moves() const noexcept {
        return std::span{moves_}.first(length_);
    }
    void clear() noexcept { length_ = 0; }
    void set(Move move) noexcept {
        moves_[0] = move;
        length_   = 1;
    }

    /// A continuous-four step prefixes both the threat and its forced reply.
    void prepend(Move move, const PrincipalVariation& child, Move block = {}) noexcept {
        assert(this != &child);
        set(move);
        if (block.valid())
            moves_[length_++] = block;
        assert(length_ + child.length_ <= moves_.size());
        std::ranges::copy(child.moves(), moves_.begin() + length_);
        length_ += child.length_;
    }

private:
    std::array<Move, BOARD_CELLS> moves_{};
    std::size_t                   length_ = 0;
};

struct RootResult {
    Score              score = SCORE_NONE;
    int                depth = 0;
    PrincipalVariation pv;
};

struct MoveHints {
    Move                cached;
    std::array<Move, 2> killers{};
    Move                counter;
};

}  // namespace PentaZen
