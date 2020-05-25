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

// TTEntry struct is the 8-byte transposition table entry, defined as below:
// zkey         16 bit
// move         16 bit
// score        16 bit
// bound type   8 bit
// depth        8 bit
struct TTEntry {

public:
    UInt16 zkey() const { return zkey_tt; }
    Move   move() const { return move_tt; }
    Score score() const { return score_tt; }
    Bound bound() const { return bound_tt; }
    Depth depth() const { return depth_tt; }

    void save(ZobristKey k, Move m, Score sc, Bound b, Depth d);

private:
    UInt16 zkey_tt;
    Move move_tt;
    Score score_tt;
    Bound bound_tt;
    Depth depth_tt;
};

static_assert(sizeof(TTEntry) == 8, "TT entry should be 8 bytes");

// A Transposition Table consists a power of 2 number of TTEntry. Each non-empty
// entry contains information of one position. Our TTEntry size could perfectly
// divide the cache line size.
class TranspositionTable {

public:
    TranspositionTable(UInt64 size);
    ~TranspositionTable();

    void clear();
    bool probe(TTEntry *&tte, const UInt64 zkey) const;
    void resize(UInt64 size);

private:
    TTEntry *mem;
    UInt64 ttSize;
};

extern TranspositionTable TT;
