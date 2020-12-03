/*      _____                __    ______
 *     / ___ \              / /   /___  /
 *    / /__/ /___  ____  __/ /_______/ /    ____  ____
 *   / _____/ __ \/ __ \/_   _/ __  / /    / __ \/ __ \
 *  / /    /  ___/ / / / / /_/ /_/ / /____/  ___/ / / /
 * /_/     \____/_/ /_/ /___/\__,_/______/\____/_/ /_/
 *
 * PentaZen, a Gomoku/Renju playing engine developed by Sun Yuliang.
 */

#include "tt.h"

TranspositionTable TT;  // Our global transposition table

// TTEntry::save() populates the TTEntry with a new node's data, possibly
// overwriting an old position. Update is not atomic and can be racy.
void TTEntry::save(ZobristKey k, Move m, Score sc, Bound b, Depth d) {
    ZobristKey upper32 = k >> 32;

    // Perserve any existing move for the same position
    if (m || upper32!= zkey32)
        move16 = m;

    // Overwrite less valuable entries
    if (b == BOUND_EXACT || upper32 != zkey32 || d > depth8 - 4 * ONE_PLY) {
        zkey32    = (UInt32)upper32;
        score16   = sc;
        genBound8 = (Bound)(TT.generation8 | b);
        depth8    = d;
    }
}

// TranspositionTable::resize() sets the size of the transposition table,
// measured in megabytes. Transposition table consists of a power of 2 number
// of clusters and each cluster consists of ClusterSize number of TTEntry.
void TranspositionTable::resize(size_t mbSize) {
    clusterCount = mbSize * 1024 * 1024 / sizeof(Cluster);

    free(mem);
    mem = malloc(clusterCount * sizeof(Cluster) + CacheLineSize - 1);
    if (!mem) {
        sync_cout << "MESSAGE failed to allocate " << mbSize << "mb for hash table" << sync_endl;
        return;
    }

    table = (Cluster*)((uintptr_t(mem) + CacheLineSize - 1) & ~(CacheLineSize - 1));
    clear();
}

// TranspositionTable::clear() initializes the entire transposition table to zero
void TranspositionTable::clear() {
    memset(table, 0, clusterCount * sizeof(Cluster));
}

// TranspositionTable::probe() looks up the current position in the transposition
// table. It returns true and a pointer to the TTEntry if the position is found.
// Otherwise, it returns false and a pointer to an empty or least valuable TTEntry
// to be replaced later. The replace value of an entry is calculated as its depth
// minus 8 times its relative age. TTEntry t1 is considered more valuable than
// TTEntry t2 if its replace value is greater than that of t2.
TTEntry *TranspositionTable::probe(const ZobristKey key, bool &found) const {
    TTEntry *const tte = first_entry(key);

    for (auto i = 0; i < ClusterSize; ++i)
        if (!tte[i].zkey32 || tte[i].zkey32 == key >> 32) {
            tte[i].genBound8 = Bound(generation8 | tte[i].bound());

            return found = (bool)tte[i].zkey32, &tte[i];
        }

    // Find an entry to be replaced according to the replacement strategy
    TTEntry* replace = tte;
    for (auto i = 1; i < ClusterSize; ++i)
        // Due to our packed storage format for generation and its cyclic
        // nature we add 259 (256 is the modulus plus 3 to keep the lowest
        // two bound bits from affecting the result) to calculate the entry
        // age correctly even after generation8 overflows into the next cycle.
        if (  replace->depth8 - ((259 + generation8 - replace->genBound8) & 0xFC) * 2
            >   tte[i].depth8 - ((259 + generation8 -   tte[i].genBound8) & 0xFC) * 2)
            replace = &tte[i];

    return found = false, replace;
}
