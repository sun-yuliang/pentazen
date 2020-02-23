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

    Board();
    Board(const Board&) = delete;
    Board &operator=(const Board&) = delete;

    // Initializer
    void init();

    // query functions
    int query(Piece p, Material m) const;
    int query(Piece p, Move m, MaterialMask mm) const;

    // Doing and undoing moves
    void do_move(Move m);
    void do_move(int r, int f);
    void do_move(std::string s);
    void undo_move();

private:
    // Helper tables
    int indexOfTable[BOARD_CAPACITY][DIRECTION_NB];
    int indexOnTable[BOARD_CAPACITY][DIRECTION_NB];

    // High level helpers
    void reset();
    bool in_board(Move m) const;
    int index_of(Move m, Direction d) const;
    int index_on(Move m, Direction d) const;
    int query_vectorBoard(int ind, Direction d, const Interval &itv) const;
    int query_see(Piece p, Move m, Direction d, MaterialMask mm) const;
    void update_vectorBoard(Move m);
    void restore_vectorBoard(Move m);
    void update_interval(Move m);
    void restore_interval(Move m);

    // Low level helpers
    Move start_of(Move m, Direction d) const;
    Move end_of(Move m, Direction d) const;
    int mdiag_of(Move m) const;
    int adiag_of(Move m) const;
    int mdiag_index_on(Move m) const;
    int adiag_index_on(Move m) const;
    int index_of_helper(Move m, Direction d) const;

    // Data members
    int pieceCnt;
    Piece sideToMove;
    Move pieceList[MAX_MOVE_SIZE];
    Piece board[BOARD_CAPACITY];
    uint32_t vectorBoard[COLOR_NB][VECTOR_SIZE];
    Interval interval[COLOR_NB][DIRECTION_NB][BOARD_CAPACITY];
    uint16_t material[MAX_STACK_SIZE][COLOR_NB][MATERIAL_NB];
    uint16_t see[COLOR_NB][VECTOR_SIZE][BOARD_SIDE];
};

std::ostream &operator<<(std::ostream &os, const Board &bd);

inline bool Board::in_board(Move m) const
{
    return board[m] != PIECE_INVALID;
}

inline int Board::index_of(Move m, Direction d) const
{
    return indexOfTable[m][d];
}

inline int Board::index_on(Move m, Direction d) const
{
    return indexOnTable[m][d];
}

inline void Board::update_vectorBoard(Move m)
{
    for (auto d = Direction(0); d != DIRECTION_NB; ++d)
        set_bit<uint32_t>(vectorBoard[sideToMove - 1][index_of(m, d)], index_on(m, d));
}

inline void Board::restore_vectorBoard(Move m)
{
    for (auto d = Direction(0); d != DIRECTION_NB; ++d)
        reset_bit<uint32_t>(vectorBoard[sideToMove - 1][index_of(m, d)], index_on(m, d));
}

inline int Board::query_vectorBoard(int ind, Direction d, const Interval &itv) const
{
    return get_bits<uint32_t>(vectorBoard[ind][d], itv.start, itv.end);
}

inline int Board::query_see(Piece p, Move m, Direction d, MaterialMask mm) const
{
    return see[p - 1][index_of(m, d)][index_on(m, d)] & mm;
}

inline int Board::query(Piece p, Material m) const
{
    return material[pieceCnt][p][m];
}

inline int Board::query(Piece p, Move m, MaterialMask mm) const
{
    int ret = 0;
    for (auto d = Direction(0); d != DIRECTION_NB; ++d)
        ret += query_see(p, m, d, mm);
    return ret;
}
