#pragma once

#include "core/types.h"

#include <bitset>

namespace PentaZen {

struct ScoredMove {
    Move  move;
    Score score;

    bool operator<(const ScoredMove& other) const { return score < other.score; }
};

// The board copies its candidate list to the next ply. A count, unlike an
// end pointer into the storage, remains valid after a value copy.
template<typename T>
class MoveList {
    static_assert(std::same_as<T, Move> || std::same_as<T, ScoredMove>);

public:
    T*       begin() { return moves_.data(); }
    T*       end() { return begin() + size_; }
    const T* begin() const { return moves_.data(); }
    const T* end() const { return begin() + size_; }
    int      size() const { return size_; }

    void reset() {
        size_ = 0;
        present_.reset();
    }
    bool contains(Move m) const {
        assert(is_ok(m));
        return present_[m];
    }
    void insert(Move m, Score score = SCORE_NONE) {
        if (contains(m))
            return;
        assert(size_ < MOVE_SIZE);
        present_.set(m);
        if constexpr (std::same_as<T, Move>)
            moves_[size_++] = m;
        else
            moves_[size_++] = {m, score};
    }
    void remove(Move m)
        requires std::same_as<T, Move>
    {
        if (!contains(m))
            return;
        const auto pos = std::find(begin(), end(), m);
        *pos           = moves_[--size_];
        present_.reset(m);
    }

private:
    std::array<T, MOVE_SIZE>   moves_{};
    std::bitset<MOVE_CAPACITY> present_;
    int                        size_ = 0;
};

}  // namespace PentaZen
