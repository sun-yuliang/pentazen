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

    MoveGen() : ttMove(MOVE_NONE), picked(0), scored(false) { movelist.reset(); }
    MoveGen(Move ttm) : ttMove(ttm), picked(0), scored(false) { movelist.reset(); }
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
    ExtMove next_move(Board &bd);

private:
    MoveList<ExtMove> movelist;
    Move ttMove;
    int picked;
    bool scored;

    void score_all(Board &bd);
};

std::ostream &operator<<(std::ostream &os, const MoveGen &mg);
