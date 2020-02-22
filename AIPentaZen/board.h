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

#include <iostream>

#include "type.h"

struct Interval {

    int start;
    int end;

    Interval() = default;
    int length() { return end - start; }
};

class Board {
    friend std::ostream &operator<<(std::ostream &os, const Board &bd);

public:
    void init();

    Board();
    Board(const Board&) = delete;
    Board &operator=(const Board&) = delete;

    // Doing and undoing moves
    void do_move(Move m);
    void do_move(int r, int f);
    void undo_move();

private:
    // General helpers
    void reset();
    bool in_board(Move m) const;
    Move start_of(Move m, Direction d) const;
    Move end_of(Move m, Direction d) const;
    int mdiag_of(Move m) const;
    int adiag_of(Move m) const;
    int mdiag_index_of(Move m) const;
    int adiag_index_of(Move m) const;
    int index_of_helper(Move m, Direction d) const;

    // Doing move helpers
    void update_interval(Move m);
    void restore_interval(Move m);

    // Data members
    Piece board[BOARD_CAPACITY];
    Move pieceList[MAX_MOVE_SIZE];
    uint32_t vector_board[COLOR_NB][VECTOR_SIZE];
    Interval interval[COLOR_NB][DIRECTION_NB][BOARD_CAPACITY];
    int pieceCnt;
    Piece sideToMove;
};

std::ostream &operator<<(std::ostream &os, const Board &bd);

inline bool Board::in_board(Move m) const
{
    return board[m] != PIECE_INVALID;
}
