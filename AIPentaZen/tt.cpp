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

TranspositionTable TT;

// TTEntry::save() saves a TTEntry
void TTEntry::save(ZobristKey k, Move m, Score sc, Bound b, Depth d)
{
    // Perserve any existing move for the same position
    if (m || (k >> 32) != zkey32)
        move16 = m;

    // Overwrite less valuable entries
    if (   (k >> 32) != zkey32
        ||  d > depth8 - 4 * ONE_PLY
        ||  b == BOUND_EXACT)
    {
        zkey32    = (UInt32)(k >> 32);
        score16   = sc;
        genBound8 = (Bound)(TT.generation8 | b);
        depth8    = d;
    }
}

// TranspositionTable::resize() sets the size of the transposition table, which
// consists of a power of 2 number of clusters
void TranspositionTable::resize(size_t mb)
{
    clusterCnt = mb * 1024 * 1024 / sizeof(Cluster);

    free(mem);
    mem = malloc(clusterCnt * sizeof(Cluster) + CacheLineSize - 1);

    if (!mem)
    {
        sync_cout << "MESSAGE failed to allocate " << mb << "mb for hash table" << sync_endl;
        return;
    }

    table = (Cluster*)((uintptr_t(mem) + CacheLineSize - 1) & ~(CacheLineSize - 1));
    clear();
}

// TranspositionTable::probe() looks up the current position in the transposition
// table. It returns true and a pointer to the TTEntry if the position is found.
// Otherwise, it returns false and a pointer to an empty or least valuable TTEntry
// to be replaced later. The replace value of an entry is calculated as its depth
// minus 8 times its relative age. TTEntry t1 is considered more valuable than
// TTEntry t2 if its replace value is greater than that of t2.
TTEntry *TranspositionTable::probe(const ZobristKey k, bool &found) const
{
    TTEntry *const tte = first_entry(k);

    for (auto i = 0; i < ClusterSize; ++i)
        if (!tte[i].zkey32 || tte[i].zkey32 == k >> 32)
        {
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
