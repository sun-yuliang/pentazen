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
// generation   6 bit
// bound type   2 bit
// depth        8 bit
struct TTEntry {

public:
    Move move() const { return static_cast<Move>(move16); }
    Score score() const { return static_cast<Score>(score16); }
    Bound bound() const { return static_cast<Bound>(genBound8 & 3u); }
    int depth() const { return depth8; }
    void save(UInt64 k, Move m, Score sc, Bound b, Depth d);

private:
    UInt16 key16;
    Move move16;
    Score score16;
    UInt8 genBound8;
    UInt8 depth8;
};

static_assert(sizeof(TTEntry) == 8, "TTEntry size incorrect");
