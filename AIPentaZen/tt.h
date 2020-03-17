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

#include "type.h"

// Set according to system requirement
constexpr int TT_SIZE = 1u << 25;

// TTEntry struct is the 8-byte transposition table entry, defined as below:
// key          16 bit
// move         16 bit
// score        16 bit
// generation   6 bit
// bound type   2 bit
// depth        8 bit
struct TTEntry {
    
    friend class TranspositionTable;

public:
    Move move() const { return move_tt; }
    Score score() const { return score_tt; }
    Bound bound() const { return bound_tt; }
    Depth depth() const { return depth_tt; }
    void save(UInt64 k, Move m, Score sc, Bound b, Depth d);

private:
    UInt16 key_tt;
    Move move_tt;
    Score score_tt;
    Bound bound_tt;
    Depth depth_tt;
};

static_assert(sizeof(TTEntry) == 8, "TTEntry size incorrect");

inline void TTEntry::save(UInt64 k, Move m, Score sc, Bound b, Depth d)
{
    assert(is_ok(m));
    assert(is_ok(sc));

    // Overwrite if the new one is deeper or more exact
    if (d > depth_tt || (b == BOUND_EXACT && bound_tt != BOUND_EXACT))
    {
        key_tt = static_cast<UInt16>(k >> 48);
        move_tt = m;
        score_tt = sc;
        bound_tt = b;
        depth_tt = d;
    }
}

// A Transposition Table consists a power of 2 number of TTEntry. Each non-empty
// entry contains information of exactly one position. Our TTEntry size is 8 bytes,
// which can perfectly divide the cache line size.
class TranspositionTable {

public:
    TranspositionTable() { clear(); }
    TranspositionTable(const TranspositionTable&) = delete;
    TranspositionTable &operator=(const TranspositionTable&) = delete;

    void clear() { memset(TTBase, 0, sizeof(TTBase)); }
    bool probe(TTEntry *tte, const UInt64 key) const
    {
        tte = const_cast<TTEntry*>(&TTBase[key & (TT_SIZE - 1)]);
        return tte->key_tt == key >> 48 ? true : false;
    }

private:
    TTEntry TTBase[TT_SIZE];
};
