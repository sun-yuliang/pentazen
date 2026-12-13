#pragma once

#include "core/types.h"

#include <algorithm>
#include <array>
#include <bitset>
#include <cassert>
#include <concepts>
#include <span>

namespace PentaZen {

struct ScoredMove {
    Move  move;
    Score score;

    [[nodiscard]] bool operator<(const ScoredMove& other) const noexcept {
        return score < other.score;
    }
};

/// A value copy retains both insertion order and membership. The first
/// insertion wins when a move belongs to several tactical categories.
template<typename T>
class MoveList {
    static_assert(std::same_as<T, Move> || std::same_as<T, ScoredMove>);

public:
    [[nodiscard]] int                size() const noexcept { return size_; }
    [[nodiscard]] std::span<T>       moves() noexcept { return std::span{moves_}.first(size_); }
    [[nodiscard]] std::span<const T> moves() const noexcept {
        return std::span{moves_}.first(size_);
    }
    [[nodiscard]] bool contains(Move move) const noexcept {
        assert(move.valid());
        return present_[move.index()];
    }

    void clear() noexcept {
        size_ = 0;
        present_.reset();
    }

    void insert(T candidate) noexcept {
        const Move move = square(candidate);
        if (contains(move))
            return;
        assert(size_ < BOARD_CELLS);
        present_.set(move.index());
        moves_[size_++] = candidate;
    }

    void remove(Move move) noexcept
        requires std::same_as<T, Move>
    {
        if (!contains(move))
            return;
        // The swapped-in last element determines the next generation's order.
        const auto active = moves();
        const auto found  = std::ranges::find(active, move);
        assert(found != active.end());
        *found = moves_[--size_];
        present_.reset(move.index());
    }

private:
    static Move square(Move move) noexcept { return move; }
    static Move square(ScoredMove candidate) noexcept { return candidate.move; }

    std::array<T, BOARD_CELLS> moves_{};
    std::bitset<PADDED_CELLS>  present_;
    int                        size_ = 0;
};

}  // namespace PentaZen
