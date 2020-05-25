/*      _____                __    ______
 *     / ___ \              / /   /___  /
 *    / /__/ /___  ____  __/ /_______/ /    ____  ____
 *   / _____/ __ \/ __ \/_   _/ __  / /    / __ \/ __ \
 *  / /    /  ___/ / / / / /_/ /_/ / /____/  ___/ / / /
 * /_/     \____/_/ /_/ /___/\__,_/______/\____/_/ /_/
 *
 * PentaZen, a Gomoku/Renju playing engine developed by Sun Yuliang.
 */

#include <memory.h>

#include "tt.h"

TranspositionTable TT(TT_SIZE);

// TTEntry::save() saves a TTEntry
void TTEntry::save(ZobristKey k, Move m, Score sc, Bound b, Depth d)
{
    if (d > depth_tt || (d == depth_tt && (b == BOUND_EXACT || bound_tt != BOUND_EXACT)))
    {
        zkey_tt = static_cast<UInt16>(k >> 48);
        move_tt = m;
        score_tt = sc;
        bound_tt = b;
        depth_tt = d;
    }
}

// TranspositionTable constructor allocates and resets the memory according to the
// requested size
TranspositionTable::TranspositionTable(UInt64 size)
{
    ttSize = size;
    mem = (TTEntry*)malloc(ttSize * sizeof(TTEntry));
    clear();
}

// TranspositionTable destructor releases the allocated memory
TranspositionTable::~TranspositionTable()
{
    free(mem);
}

// TranspositionTable::clear() resets the allocated memory to zero
void TranspositionTable::clear()
{
    memset(mem, 0, ttSize * sizeof(TTEntry));
}

// TranspositionTable::probe() looks up the current position in the transposition
// table by zkey. It returns true and updates the TTEntry reference pointer if the
// position is found. Otherwise, it returns false and leaves the pointer unchanged.
bool TranspositionTable::probe(TTEntry *&tte, const UInt64 zkey) const
{
    tte = const_cast<TTEntry*>(&mem[zkey & (ttSize - 1)]);

    assert(tte != nullptr);

    return tte->zkey() == zkey >> 48 ? true : false;
}

// TranspositionTable::resize() sets the size of the transposition table
void TranspositionTable::resize(UInt64 size)
{
    free(mem);
    ttSize = size;
    mem = (TTEntry*)malloc(ttSize * sizeof(TTEntry));
    clear();
}
