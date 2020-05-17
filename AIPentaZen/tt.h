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
// key          16 bit
// move         16 bit
// score        16 bit
// bound type   8 bit
// depth        8 bit
struct TTEntry {
    
    friend class TranspositionTable;

public:
    Move move() const { return move_tt; }
    Score score() const { return score_tt; }
    Bound bound() const { return bound_tt; }
    Depth depth() const { return depth_tt; }

    void save(ZobristKey k, Move m, Score sc, Bound b, Depth d)
    {
        if (d > depth_tt || (d == depth_tt && (b == BOUND_EXACT || bound_tt != BOUND_EXACT)))
        {
            key_tt = static_cast<UInt16>(k >> 48);
            move_tt = m;
            score_tt = sc;
            bound_tt = b;
            depth_tt = d;
        }
    }

private:
    UInt16 key_tt;
    Move move_tt;
    Score score_tt;
    Bound bound_tt;
    Depth depth_tt;
};

static_assert(sizeof(TTEntry) == 8, "TTEntry size incorrect");

// A Transposition Table consists a power of 2 number of TTEntry. Each non-empty
// entry contains information of exactly one position. Our TTEntry size is 8 bytes,
// which can perfectly divide the cache line size.
class TranspositionTable {

public:
    TranspositionTable(UInt64 size)
    {
        ttSize = size;
        mem = (TTEntry*)malloc(ttSize * sizeof(TTEntry));
        clear();
    }

    ~TranspositionTable() { free(mem); }
    TranspositionTable(const TranspositionTable&) = delete;
    TranspositionTable &operator=(const TranspositionTable&) = delete;

    void clear() { memset(mem, 0, ttSize * sizeof(TTEntry)); }

    bool probe(TTEntry *&tte, const UInt64 key) const
    {
        tte = const_cast<TTEntry*>(&mem[key & (ttSize - 1)]);

        assert(tte != nullptr);

        return tte->key_tt == key >> 48 ? true : false;
    }

private:
    TTEntry *mem;
    UInt64 ttSize;
};
