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

#include "board.h"
#include "movelist.h"
#include "type.h"

enum GenType { WIN, LOSE, DEFEND_B4, DEFEND_F3, ALL, LEGAL };

// MoveGen class is used to generate moves as the requested type and
// pick one move at a time from the current position.
class MoveGen {

    friend std::ostream &operator<<(std::ostream &os, const MoveGen &mg);

public:
    MoveGen(); 
    MoveGen(const MoveGen &) = delete;
    MoveGen &operator=(const MoveGen &) = delete;

    void reset();
    template <GenType T> void generate(const Board &bd);
    Move next_move();

private:
    void score();

    MoveList<ExtMove> movelist;
};

inline void MoveGen::reset()
{
    movelist.reset();
}

inline std::ostream &operator<<(std::ostream &os, const MoveGen &mg)
{
    std::cout << mg.movelist;
    return os;
}
