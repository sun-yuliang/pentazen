/*      _____                __    ______
 *     / ___ \              / /   /___  /
 *    / /__/ /___  ____  __/ /_______/ /    ____  ____
 *   / _____/ __ \/ __ \/_   _/ __  / /    / __ \/ __ \
 *  / /    /  ___/ / / / / /_/ /_/ / /____/  ___/ / / /
 * /_/     \____/_/ /_/ /___/\__,_/______/\____/_/ /_/
 *
 * PentaZen, a Gomoku/Renju playing engine developed by Sun Yuliang.
 */

#pragma once

#include <algorithm>
#include <memory.h>

#include "type.h"

constexpr int BITBOARD_SIZE = MOVE_CAPACITY / 64 + 1;

struct ExtMove {
    Move move;
    Score value;
};

// Bitboard struct stores moves using several 64-bit unsigned integers. All
// methods are of constant time complexity. Random access is not available.
struct BitBoard {

public:
    BitBoard() { reset(); }
    void reset() { memset(bitboard, 0, sizeof(bitboard)); }
    bool contains(Move m) const { return bitboard[m >> 6] & (UInt64(1) << (m & 0x3f)); }
    void insert(Move m) { bitboard[m >> 6] |= (UInt64(1) << (m & 0x3f)); }
    void remove(Move m) { bitboard[m >> 6] &= ~(UInt64(1) << (m & 0x3f)); }

private:
    UInt64 bitboard[BITBOARD_SIZE];
};

// MoveList class stores Extmove.
class MoveList {

public:
    typedef ExtMove* iterator;
    typedef const ExtMove* const_iterator;
    typedef std::size_t size_type;

    MoveList() { reset(); }
    iterator begin() { return movelist; }
    iterator end() { return one_past_the_end; }
    const_iterator begin() const { return movelist; }
    const_iterator end() const { return one_past_the_end; }
    size_type size() const { return one_past_the_end - movelist; }
    void reset();
    bool contains(Move m) const;
    void insert(Move m, Score s = SCORE_INVALID);
    void remove(Move m);

private:
    ExtMove movelist[MOVE_SIZE + 1], *one_past_the_end;
    BitBoard bitboard;
};

inline void MoveList::reset()
{
    one_past_the_end = movelist;
    bitboard.reset();
}

inline bool MoveList::contains(Move m) const
{
    assert(is_ok(m));

    return bitboard.contains(m);
}

inline void MoveList::insert(Move m, Score s)
{
    assert(is_ok(m));

    if (!contains(m))
    {
        *one_past_the_end++ = {m, s};
        bitboard.insert(m);
    }
}

inline void MoveList::remove(Move m)
{
    assert(is_ok(m));

    if (contains(m))
    {
        ExtMove *pos = const_cast<ExtMove*>(std::find_if(begin(), end(), 
                           [m](const ExtMove &em) { return em.move == m; }));
        *pos = *--one_past_the_end;
        bitboard.remove(m);
    }
}

inline std::ostream &operator<<(std::ostream &os, const ExtMove &em)
{
    std::cout << "[" << em.move << " " << em.value << "]";
    return os;
}

inline std::ostream &operator<<(std::ostream &os, const MoveList &ml)
{
    for (auto &i : ml)
        std::cout << i;
    return os;
}
