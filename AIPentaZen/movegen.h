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

#include "search.h"

enum GenType { WLD, DEFEND_B4, DEFEND_F3, ALL, DEFAULT };
enum SortType { STABLE, PARTIAL };

// MoveGen class is used to generate moves as the requested type and pick one
// move at a time from the current position.
class MoveGen {

    friend std::ostream &operator<<(std::ostream &os, const MoveGen &mg);

public:
    typedef MoveList<ExtMove>::iterator iterator;
    typedef const MoveList<ExtMove>::const_iterator const_iterator;
    typedef MoveList<ExtMove>::size_type size_type;

    MoveGen() : picked(0), ttMove(MOVE_NONE) { movelist.reset(); }
    MoveGen(Move ttm) : picked(0), ttMove(ttm) { movelist.reset(); }
    MoveGen(const MoveGen &) = delete;
    MoveGen &operator=(const MoveGen &) = delete;

    iterator begin() { return movelist.begin(); }
    iterator end() { return movelist.end(); }
    iterator current() { return movelist.begin() + picked; }
    const_iterator begin() const { return movelist.begin(); }
    const_iterator end() const { return movelist.end(); }
    const_iterator current() const { return movelist.begin() + picked; }
    int size() const { return movelist.size(); }

    template <GenType T> ExtMove generate(Board &bd);
    ExtMove next_move();

private:
    MoveList<ExtMove> movelist;
    int picked;
    Move ttMove;

    Score bonus(Board &bd, Move m);
};

std::ostream &operator<<(std::ostream &os, const MoveGen &mg);

inline Score MoveGen::bonus(Board &bd, Move m)
{
    Score ret = SCORE_ZERO;

    // Bonus for moves defending opponent's forming multi B4 or F3. This avoids
    // these moves being aborted by move count pruning.
    if (   bd.query<US, INC>(bd.oppoToMove, m, B4) == 1
        && bd.query<US, INC>(bd.oppoToMove, m, F3) == 1)
            ret += DEFEND_43_BONUS;     // 43

    if (bd.rule != RENJU || bd.oppoToMove == WHITE)
        if (bd.query<US, INC>(bd.oppoToMove, m, F3) >= 2)
            ret += DEFEND_33_BONUS;     // 33

    return ret;
}
