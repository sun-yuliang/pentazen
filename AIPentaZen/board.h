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

#include <array>
#include <vector>

#include "movelist.h"
#include "type.h"

enum SideType { US, OPP };
enum Operation { INC, DEC };

class F3Pack;
typedef std::vector<F3Pack> F3Packs;

// NArray is a generic N-dimensional array. The first template parameter T is
// the base type of the array, the other template parameters (Size and Sizes)
// encode the dimensions of the array.
template <typename T, int Size, int... Sizes>
struct NArray : public std::array<NArray<T, Sizes...>, Size> {

    // Fill the array with v
    void fill(const T &v)
    {
        T *p = reinterpret_cast<T*>(this);
        std::fill(p, p + sizeof(*this) / sizeof(T), v);
    }
};

template <typename T, int Size>
struct NArray<T, Size> : public std::array<T, Size> {};

// Interval struct stores a begin and an end index with some basic functions,
// working like iterators
struct Interval {

public:
    Interval() = default;
    void init(int bg, int ed) { begin_p = bg; end_p = ed; }
    int begin() const { return begin_p; }
    int end() const { return end_p; }
    int length() const { return end_p - begin_p; }
    void set_begin(int bg) { begin_p = bg; }
    void set_end(int ed) { end_p = ed; }

private:
    int begin_p;
    int end_p;
};

// Board class is the most important class, storing all necessary information
// for board operations in searching and game playing.
class Board {

    friend std::ostream &operator<<(std::ostream &os, Board &bd);
    friend class F3Pack;
    friend class MoveGen;
    friend class Search;

public:
    Board();
    Board(const Board &) = delete;
    Board &operator=(const Board &) = delete;

    // Doing and undoing moves
    void do_move(Move m);
    void do_move(int r, int f);
    void do_move(const std::string &s);
    void undo_move();

    // other functions
    void reset();
    void set_rule(Rule r);
    bool empty() const;
    bool is_empty(Move m) const;
    int query(Piece p, Material m) const;
    int query_inc(Piece p, Material m) const;
    template <SideType, Operation> int query(Piece p, Move m, Material mat) const;
    Score see_of(Move m, double atk = 1.0, double def = 1.0) const;
    Score evaluate() const;
    Piece check_wld_already() const;
    Piece check_wld(int &offset) const;

private:
    // Helper tables
    static NArray<int,   MOVE_CAPACITY,    DIRECTION_NB>  indexOfTable;
    static NArray<int,   MOVE_CAPACITY,    DIRECTION_NB>  indexOnTable;
    static NArray<Score, 16384>                           scoreTable;

    // Data members
    Rule rule;
    int pieceCnt;
    Piece sideToMove;
    Piece oppoToMove;

    // High level helpers
    int index_of(Move m, Direction d) const;
    int index_on(Move m, Direction d) const;
    void update_vectorBoard(Move m);
    void restore_vectorBoard(Move m);
    void update_material_see(Move m);
    void restore_see(Move m);
    void update_interval(Move m);
    void restore_interval(Move m);
    void update_movelist(Move m);

    // Low level helpers
    int query_vectorBoard(Piece p, int vind, const Interval &itv) const;
    bool query_see(Piece p, int vind, int sind, UInt32 mask) const;
    template <Operation>
    void line_update(Piece p, Move m, Direction d, const Interval &itv);

    // Data members
    NArray <Move,           MOVE_SIZE>                                             pieceList;
    NArray <Piece,          MOVE_CAPACITY>                                         board;
    NArray <Int16,          PIECE_NB,     MATERIAL_NB>                             materialInc;
    NArray <Int16,          STACK_SIZE,   PIECE_NB,     MATERIAL_NB>               material;
    NArray <Score,          STACK_SIZE,   PIECE_NB>                                score;
    NArray <UInt32,         STACK_SIZE,   PIECE_NB,     DIRECTION_NB, BOARD_SIDE>  seeStack;
    NArray <UInt32,         PIECE_NB,     VECTOR_SIZE,  BOARD_SIDE>                see;
    NArray <UInt32,         PIECE_NB,     VECTOR_SIZE>                             vectorBoard;
    NArray <Interval,       PIECE_NB,     VECTOR_SIZE,  BOARD_SIDE>                interval;
    NArray <MoveList<Move>, STACK_SIZE>                                            mListStack;
    NArray <F3Packs,        STACK_SIZE>                                            F3Stack;
};

std::ostream &operator<<(std::ostream &os, const Board &bd);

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
        set_bit<UInt32>(vectorBoard[sideToMove][index_of(m, d)], index_on(m, d));
}

inline void Board::restore_vectorBoard(Move m)
{
    for (auto d = Direction(0); d != DIRECTION_NB; ++d)
        reset_bit<UInt32>(vectorBoard[sideToMove][index_of(m, d)], index_on(m, d));
}

inline void Board::set_rule(Rule r)
{
    rule = r;
}

inline bool Board::empty() const
{
    return pieceCnt == 0;
}

inline bool Board::is_empty(Move m) const
{
    return board[m] == EMPTY;
}

inline int Board::query_vectorBoard(Piece p, int vind, const Interval &itv) const
{
    return get_bits<UInt32>(vectorBoard[p][vind], itv.begin(), itv.end());
}

inline bool Board::query_see(Piece p, int vind, int sind, UInt32 mask) const
{
    return see[p][vind][sind] & mask;
}

inline int Board::query(Piece p, Material m) const
{
    return material[pieceCnt][p][m];
}

inline int Board::query_inc(Piece p, Material m) const
{
    return materialInc[p][m];
}

template <> inline int Board::query<US, INC>(Piece p, Move m, Material mat) const
{
    assert(is_ok(m));
    assert(C6 <= mat && mat <= B1);

    int ret = 0;
    UInt32 mask = 1u << mat;

    for (auto d = Direction(0); d != DIRECTION_NB; ++d)
        ret += query_see(p, index_of(m, d), index_on(m, d), mask);

    return ret;
}

template <> inline int Board::query<US, DEC>(Piece p, Move m, Material mat) const
{
    assert(is_ok(m));
    assert(B4 <= mat && mat <= B1);

    int ret = 0;
    UInt32 mask = 1u << (mat + 7);

    for (auto d = Direction(0); d != DIRECTION_NB; ++d)
        ret += query_see(p, index_of(m, d), index_on(m, d), mask);

    return ret;
}

template <> inline int Board::query<OPP, INC>(Piece p, Move m, Material mat) const
{
    assert(is_ok(m));
    assert(B4 <= mat && mat <= B1);

    int ret = 0;
    UInt32 mask = 1u << (mat + 14);

    for (auto d = Direction(0); d != DIRECTION_NB; ++d)
        ret += query_see(~p, index_of(m, d), index_on(m, d), mask);

    return ret;
}

template <> inline int Board::query<OPP, DEC>(Piece p, Move m, Material mat) const
{
    assert(is_ok(m));
    assert(B4 <= mat && mat <= B1);

    int ret = 0;
    UInt32 mask = 1u << (mat + 21);

    for (auto d = Direction(0); d != DIRECTION_NB; ++d)
        ret += query_see(~p, index_of(m, d), index_on(m, d), mask);

    return ret;
}

inline Score Board::evaluate() const
{
    return score[pieceCnt][sideToMove] - score[pieceCnt][oppoToMove];
}

// F3Pack class wraps up the necessary information of one F3
class F3Pack {

public:
    Piece piece;
    Move move;
    Direction direction;
    Move F4a[2] = { MOVE_NONE, MOVE_NONE };
    Move F3d[3] = { MOVE_NONE, MOVE_NONE, MOVE_NONE };

    F3Pack() = default;
    F3Pack(Piece p, Move m, Direction d) : piece(p), move(m), direction(d) { }
    bool empty() const;
    bool valid(const Board &bd) const;
};

inline bool F3Pack::empty() const
{
    return F4a[0] == MOVE_NONE;
}

inline bool F3Pack::valid(const Board &bd) const
{
    if (bd.rule == RENJU && piece == BLACK)
    {
        for (auto &i : F4a)
            if (   bd.is_empty(i)
                && bd.query<US, INC>(piece, i, F4) == 1
                && bd.query<US, INC>(piece, i, B4) == 0)
                return true;
    }
    else
    {
        for (auto &i : F4a)
            if (   bd.is_empty(i)
                && bd.query<US, INC>(piece, i, F4) > 0)
                return true;
    } 
    return false;
}

inline bool operator==(const F3Pack &lhs, const F3Pack &rhs)
{
    return lhs.piece == rhs.piece && lhs.move == rhs.move && lhs.direction == rhs.direction;
}
