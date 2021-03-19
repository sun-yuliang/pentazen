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

#include <cstring>

#pragma pack(push, 2)

// TTEntry struct is the 10-byte transposition table entry, defined as below:
// zkey         32 bit
// move         16 bit
// score        16 bit
// generation    6 bit
// bound type    2 bit
// depth         8 bit
struct TTEntry {
    UInt32 zkey() const {
        return zkey32;
    }
    Move move() const {
        return move16;
    }
    Score score() const {
        return score16;
    }
    Bound bound() const {
        return Bound(genBound8 & 0x3);
    }
    Depth depth() const {
        return depth8;
    }

    void save(ZobristKey k, Move m, Score sc, Bound b, Depth d);

private:
    friend class TranspositionTable;

    UInt32 zkey32;
    Move   move16;
    Score  score16;
    Bound  genBound8;
    Depth  depth8;
};

#pragma pack(pop)

static_assert(sizeof(TTEntry) == 10, "TT entry should be 10 bytes");

// A TranspositionTable is an array of Cluster, of size clusterCount. Each
// cluster consists of ClusterSize number of TTEntry. Each non-empty TTEntry
// contains information on exactly one position. The size of a Cluster should
// divide the size of a cache line for best performance, as the cacheline is
// prefetched when possible.
class TranspositionTable {
    static constexpr int ClusterSize   = 3;
    static constexpr int CacheLineSize = 64;

    struct Cluster {
        TTEntry entry[ClusterSize];
        char    padding[2]; // Align to a divisor of the cache line size
    };

    static_assert(sizeof(Cluster) == 32, "Unexpected Cluster size");

public:
    ~TranspositionTable() {
        free(mem);
    }
    void new_search() {
        generation8 += 4;
    } // Lower 2 bits are used by Bound
    TTEntry *probe(const ZobristKey k, bool &found) const;
    void     resize(size_t mbSize);
    void     clear();

    // The 32 lowest order bits of the key are used to get the index of cluster
    TTEntry *first_entry(ZobristKey k) const {
        return &table[((UInt32)k * (UInt64)clusterCount) >> 32].entry[0];
    }

private:
    friend struct TTEntry;

    size_t   clusterCount;
    Cluster *table;
    void *   mem;
    UInt8    generation8; // Size must not bigger than TTEntry::genBound8
};

extern TranspositionTable TT;
