#include "game/board.h"

namespace PentaZen {
// Return the winning/losing/drawing piece if the game is already over. Return
// PIECE_NONE if the game should continue.
Piece Board::outcome() const {
    if (count(BLACK, C5) > 0)
        return BLACK;

    if (count(WHITE, C5) > 0)
        return WHITE;

    if (stoneCount >= MOVE_SIZE)
        return PIECE_DRAW;

    if (sideToMove == WHITE && black_foul())
        return WHITE;

    return PIECE_NONE;
}

// Return the winning/losing/drawing piece or PIECE_NONE by quiescence check.
// If the return value is not PIECE_NONE, offset will be updated as the move
// number to game over.
Piece Board::forced_outcome(int& offset) const {
    Piece p = outcome();

    if (p != PIECE_NONE)
    {
        offset = 0;
        return p;
    }

    // side to move has F4 or B4
    if (count(sideToMove, F4) > 0 || count(sideToMove, B4) > 0)
    {
        offset = 1;
        return sideToMove;
    }

    // An open four or two independent fours cannot both be blocked.
    if (count(opponent, F4) > 0 || count(opponent, B4) >= 2)
    {
        offset = 2;
        return opponent;
    }

    // side to move has F3 and both do not have B4
    if (count(sideToMove, F3) > 0 && count(opponent, B4) == 0)
    {
        offset = 3;
        return sideToMove;
    }

    return PIECE_NONE;
}

bool Board::black_foul() const {
    return rule_ == RENJU && !count(BLACK, C5)
        && (count(BLACK, C6) || change(BLACK, F4) + change(BLACK, B4) >= 2
            || newThrees[stoneCount][BLACK] >= 2);
}

bool Board::is_foul(Move m) {
    if (rule_ != RENJU || !is_empty(m))
        return false;
    // Query black's forbidden points even when White is on move.
    const bool swap = sideToMove != BLACK;
    if (swap)
        switch_side_to_move();
    do_move(m);
    const bool foul = black_foul();
    undo_move();
    if (swap)
        switch_side_to_move();
    return foul;
}

}  // namespace PentaZen
