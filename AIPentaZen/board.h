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

enum Operation {
    INC,
    DEC
};

struct Interval {

public:
    Interval() = default;
    void init(int bg, int ed) { begin_p = bg; end_p = ed; }
    int begin() { return begin_p; }
    int end() { return end_p; }
    void set_begin(int bg) { begin_p = bg; }
    void set_end(int ed) { end_p = ed; }
    int length() { return end_p - begin_p; }

private:
    int begin_p;
    int end_p;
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
    int query(Piece p, Move m, SeeType st) const;

    // Doing and undoing moves
    void do_move(Move m);
    void do_move(int r, int f);
    void do_move(std::string s);
    void undo_move();

private:
    // Helper tables
    static int indexOfTable[MOVE_CAPACITY][DIRECTION_NB];
    static int indexOnTable[MOVE_CAPACITY][DIRECTION_NB];

    // High level helpers
    void reset();
    bool in_board(Move m) const;
    int index_of(Move m, Direction d) const;
    int index_on(Move m, Direction d) const;
    void update_vectorBoard(Move m);
    void restore_vectorBoard(Move m);
    void update_interval(Move m);
    void restore_interval(Move m);
    void update_material_see(Move m);
    void restore_see(Move m);

    // Low level helpers
    int query_vectorBoard(Piece p, int vind, Interval &itv) const;
    bool query_see(Piece p, int vind, int sind, SeeType st) const;
    template<Operation> void line_update(Piece p, int vind, Interval &itv);

    // Data members
    Rule rule;
    int pieceCnt;
    Piece sideToMove;
    Piece oppoToMove;
    Move pieceList[MOVE_SIZE];
    Piece board[MOVE_CAPACITY];
    int16_t materialInc[PIECE_NB][MATERIAL_NB];
    int16_t material[STACK_SIZE][PIECE_NB][MATERIAL_NB];
    uint32_t vectorBoard[PIECE_NB][VECTOR_SIZE];
    Interval interval[PIECE_NB][VECTOR_SIZE][BOARD_SIDE];
    uint32_t see[PIECE_NB][VECTOR_SIZE][BOARD_SIDE];
    uint32_t seeStack[STACK_SIZE][PIECE_NB][DIRECTION_NB][BOARD_SIDE];

public:
    // Display options
    static bool DisplayBoard;
    static bool DisplayPieceList;
    static bool DisplaySideToMove;
    static bool DisplayMaterial;
    static Piece TargetPiece;
    static SeeType TargetSee;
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
        set_bit<uint32_t>(vectorBoard[sideToMove][index_of(m, d)], index_on(m, d));
}

inline void Board::restore_vectorBoard(Move m)
{
    for (auto d = Direction(0); d != DIRECTION_NB; ++d)
        reset_bit<uint32_t>(vectorBoard[sideToMove][index_of(m, d)], index_on(m, d));
}

inline int Board::query_vectorBoard(Piece p, int vind, Interval &itv) const
{
    return get_bits<uint32_t>(vectorBoard[p][vind], itv.begin(), itv.end());
}

inline bool Board::query_see(Piece p, int vind, int sind, SeeType st) const
{
    return see[p][vind][sind] & st;
}

inline int Board::query(Piece p, Material m) const
{
    return material[pieceCnt][p][m];
}

inline int Board::query(Piece p, Move m, SeeType st) const
{
    int ret = 0;
    for (auto d = Direction(0); d != DIRECTION_NB; ++d)
        ret += query_see(p, index_of(m, d), index_on(m, d), st);
    return ret;
}
