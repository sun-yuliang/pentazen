/*      _____                __    ______
 *     / ___ \              / /   /___  /
 *    / /__/ /___  ____  __/ /_______/ /    ____  ____
 *   / _____/ __ \/ __ \/_   _/ __  / /    / __ \/ __ \
 *  / /    /  ___/ / / / / /_/ /_/ / /____/  ___/ / / /
 * /_/     \____/_/ /_/ /___/\__,_/______/\____/_/ /_/
 *
 * PentaZen, a Gomoku/Renju playing engine developed by Sun Yuliang.
 */

#include <cassert>
#include <iostream>

#include "type.h"

struct Interval {

    uint8_t begin;
    uint8_t end;

    Interval() = default;
    int length() { return end - begin; }
};

class Board {

    friend std::ostream &operator<<(std::ostream &os, const Board &bd);

public:
    Board();
    Board(const Board&) = delete;
    Board &operator=(const Board&) = delete;
    
    // Reset function
    void reset();

    // Doing and undoing moves
    void do_move(const Move m);
    void do_move(const int r, const int f);
    void undo_move();

private:

    // Data members
    Piece board[BOARD_CAPACITY];
    Move pieceList[MAX_MOVE_SIZE];
    int pieceCnt;
    Piece sideToMove;
};

std::ostream &operator<<(std::ostream &os, const Board &bd);
