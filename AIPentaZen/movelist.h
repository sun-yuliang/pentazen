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
#include <type_traits>

#include "type.h"

constexpr int BITBOARD_SIZE = MOVE_CAPACITY / 64 + 1;

enum SortType { STABLE, PARTIAL };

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

// MoveList class is a templated class storing Moves or ExtMoves. T can only
// be these two types. 
template <typename T>
class MoveList {

    static_assert(std::is_same<T, Move>::value || std::is_same<T, ExtMove>::value, "T should be Move or ExtMove");

public:
    typedef T* iterator;
    typedef const T* const_iterator;
    typedef std::size_t size_type;

    MoveList() { reset(); }
    MoveList(const MoveList<T> &ml);
    MoveList<T> &operator=(const MoveList<T> &ml);

    iterator begin() { return movelist; }
    iterator end() { return offTheEnd; }
    const_iterator begin() const { return movelist; }
    const_iterator end() const { return offTheEnd; }
    size_type size() const { return offTheEnd - movelist; }

    void reset();
    bool contains(Move m) const;
    void insert(Move m, Score s = SCORE_INVALID);
    void remove(Move m);
    template <SortType St> void sort(int mid = MAX_BRANCH);

private:
    T movelist[MOVE_SIZE + 1], *offTheEnd;
    BitBoard bitboard;
};

template <typename T>
inline MoveList<T>::MoveList(const MoveList<T> &ml)
{
    memcpy(movelist, ml.movelist, sizeof(movelist));
    offTheEnd = movelist + ml.size(); 
    bitboard = ml.bitboard;
}

template <typename T>
inline MoveList<T> &MoveList<T>::operator=(const MoveList<T> &ml)
{
    memcpy(movelist, ml.movelist, sizeof(movelist));
    offTheEnd = movelist + ml.size(); 
    bitboard = ml.bitboard;
    return *this;
}

template <typename T> inline void MoveList<T>::reset()
{
    offTheEnd = movelist;
    bitboard.reset();
}

template <typename T> inline bool MoveList<T>::contains(Move m) const
{
    assert(is_ok(m));

    return bitboard.contains(m);
}

template <> inline void MoveList<Move>::insert(Move m, Score s)
{
    assert(is_ok(m));

    if (!contains(m))
    {
        *offTheEnd++ = m;
        bitboard.insert(m);
    }
}

template <> inline void MoveList<ExtMove>::insert(Move m, Score s)
{
    assert(is_ok(m));

    if (!contains(m))
    {
        *offTheEnd++ = {m, s};
        bitboard.insert(m);
    }
}

template <> inline void MoveList<Move>::remove(Move m)
{
    assert(is_ok(m));

    if (contains(m))
    {
        Move *pos = std::find_if(begin(), end(), [&](const Move &e){ return e == m; });
        *pos = *--offTheEnd;
        bitboard.remove(m);
    }
}

template <> inline void MoveList<ExtMove>::remove(Move m)
{
    assert(is_ok(m));

    if (contains(m))
    {
        ExtMove *pos = std::find_if(begin(), end(), [&](const ExtMove &e){ return e.move == m; });
        *pos = *--offTheEnd;
        bitboard.remove(m);
    }
}

template <typename T>
template <SortType St> inline void MoveList<T>::sort(int mid) {}

template <>
template <> inline void MoveList<ExtMove>::sort<STABLE>(int mid)
{
    std::stable_sort(begin(), end(), [](const ExtMove &a, const ExtMove &b)
                                         { return a.value > b.value; });
}

template <>
template <> inline void MoveList<ExtMove>::sort<PARTIAL>(int mid)
{
    std::partial_sort(begin(), begin() + mid, end(), [](const ExtMove &a, const ExtMove &b)
                                                         { return a.value > b.value; });
}

inline std::ostream &operator<<(std::ostream &os, const ExtMove &em)
{
    std::cout << "[" << em.move << " " << em.value << "]";
    return os;
}

template <typename T>
inline std::ostream &operator<<(std::ostream &os, const MoveList<T> &ml)
{
    for (auto &i : ml)
        std::cout << i;
    return os;
}
