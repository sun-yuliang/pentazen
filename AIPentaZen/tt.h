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

#include <memory.h>

#include "type.h"

#pragma pack(push, 2)

// TTEntry struct is the 10-byte transposition table entry, defined as below:
// zkey         32 bit
// move         16 bit
// score        16 bit
// generation    6 bit
// bound type    2 bit
// depth         8 bit
struct TTEntry {

    friend class TranspositionTable;

    UInt32 zkey() const { return zkey32; }
    Move   move() const { return move16; }
    Score score() const { return score16; }
    Bound bound() const { return Bound(genBound8 & 3); }
    Depth depth() const { return depth8; }

    void save(ZobristKey k, Move m, Score sc, Bound b, Depth d);

private:
    UInt32 zkey32;
    Move move16;
    Score score16;
    Bound genBound8;
    Depth depth8;
};

#pragma pack(pop)

static_assert(sizeof(TTEntry) == 10, "TT entry should be 10 bytes");

// A TranspositionTable consists of a power of 2 number of clusters and each
// cluster consists of ClusterSize number of TTEntry. Each non-empty entry
// contains information of exactly one position. The size of a cluster should
// divide the size of a cache line size, to ensure that clusters never cross
// cache lines. This ensures best cache performance, as the cacheline is
// prefetched, as soon as possible.
class TranspositionTable {

    friend struct TTEntry;

public:
    ~TranspositionTable() { free(mem); }

    void new_search() { generation8 += 4; } //Lower 2 bits are used by Bound
    void clear() { memset(table, 0, clusterCnt * sizeof(Cluster)); }
    void resize(size_t mb);
    TTEntry *probe(const ZobristKey k, bool &found) const;

    // The 32 lowest order bits of the key are used to get the index of cluster
    TTEntry *first_entry(ZobristKey k) const
    {
        return &table[((UInt32)k * (UInt64)clusterCnt) >> 32].entry[0];
    }

private:
    static constexpr int CacheLineSize = 64;
    static constexpr int ClusterSize = 3;

    struct Cluster {
        TTEntry entry[ClusterSize];
        char padding[2];    // Align to a divisor of the cache line size
    };

    static_assert(CacheLineSize % sizeof(Cluster) == 0, "Cluster size incorrect");

    size_t clusterCnt;
    Cluster *table;
    void *mem;
    UInt8 generation8;  // Size must not bigger than TTEntry::genBound8
};

extern TranspositionTable TT;
