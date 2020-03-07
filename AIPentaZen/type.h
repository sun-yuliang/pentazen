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

// #define NDEBUG

#include <algorithm>
#include <cassert>
#include <cmath>
#include <iostream>
#include <stdint.h>

typedef int8_t   Int8;
typedef int16_t  Int16;
typedef int32_t  Int32;
typedef int64_t  Int64;
typedef uint8_t  UInt8;
typedef uint16_t UInt16;
typedef uint32_t UInt32;
typedef uint64_t UInt64;

static_assert(sizeof(int) == sizeof(Int32), "int should be 32 bits");

// Board size constants
constexpr int BOARD_SIDE          = 15;
constexpr int BOARD_SIDE_BIT      = 5;
constexpr int BOARD_SIDE_CAPACITY = 1 << BOARD_SIDE_BIT;
constexpr int BOARD_BOUNDARY      = 4;
constexpr int STACK_SIZE          = BOARD_SIDE * BOARD_SIDE + 1;
constexpr int VECTOR_SIZE         = BOARD_SIDE * 6 - 2;

// Direction constants
constexpr int D[4] = {
    1,                            // right
    (1 << BOARD_SIDE_BIT) - 1,    // down left
    (1 << BOARD_SIDE_BIT),        // down
    (1 << BOARD_SIDE_BIT) + 1,    // down right
};

enum Rule {
    FREESTYLE,
    STANDARD,
    RENJU,
    RULE_NB = 3
};

enum Move : UInt16 {
    MOVE_NULL     = 0,
    MOVE_SIZE     = BOARD_SIDE * BOARD_SIDE,
    MOVE_CAPACITY = BOARD_SIDE_CAPACITY * BOARD_SIDE_CAPACITY
};

// BLACK refers to the first move side, not necessary to be black.
// Same as WHITE.
enum Piece {
    BLACK         = 0,
    WHITE         = 1,
    PIECE_NB      = 2,
    EMPTY         = 2,
    PIECE_INVALID = 3
};

enum Direction {
    D_RANK,
    D_ADIAG,
    D_FILE,
    D_MDIAG,
    DIRECTION_NB = 4
};

enum Material {
    C6,
    C5,
    F4,
    B4,
    F3,
    B3,
    F2,
    B2,
    F1,
    B1,
    MATERIAL_NB = 10,
    MATERIAL_NULL = 15,
    MATERIAL_CAPACITY = 8
};

enum Score : Int32 {
    SCORE_NULL       = 0,
    SCORE_DRAW       = 0,
    SCORE_VCX        = 100000,
    SCORE_INFINITE   = 100001,
    SCORE_INVALID    = 100002,

    SCORE_VCX_THRE   =  SCORE_VCX - STACK_SIZE,
    SCORE_VCXED_THRE = -SCORE_VCX + STACK_SIZE,

    B4ScoreO = 3000,  B4ScoreI = 3000,
    F3ScoreO = 3000,  F3ScoreI = 3000,
    B3ScoreO = 1000,  B3ScoreI = 1000,
    F2ScoreO = 1000,  F2ScoreI = 1000,
    B2ScoreO = 200,   B2ScoreI = 200,
    F1ScoreO = 200,   F1ScoreI = 200,
    B1ScoreO = 10,    B1ScoreI = 10
};

#define ENABLE_ADDITION_OPERATORS_ON(T)                                                      \
constexpr T operator+(T d1, T d2) { return T(static_cast<int>(d1) + static_cast<int>(d2)); } \
constexpr T operator-(T d1, T d2) { return T(static_cast<int>(d1) - static_cast<int>(d2)); } \
constexpr T operator+(T d, int i) { return T(static_cast<int>(d) + i); }                     \
constexpr T operator-(T d, int i) { return T(static_cast<int>(d) - i); }                     \
constexpr T operator-(T d)        { return T(-static_cast<int>(d)); }                        \
inline T& operator+=(T& d1, T d2) { return d1 = d1 + d2; }                                   \
inline T& operator-=(T& d1, T d2) { return d1 = d1 - d2; }                                   \
inline T& operator+=(T& d, int i) { return d = d + i; }                                      \
inline T& operator-=(T& d, int i) { return d = d - i; }                                      \
inline T& operator++(T& d)        { return d = d + 1; }                                      \
inline T& operator--(T& d)        { return d = d - 1; }

#define ENABLE_SCALAR_OPERATORS_ON(T)                                                        \
constexpr T operator*(T d, int i) { return T(static_cast<int>(d) * i); }                     \
constexpr T operator/(T d, int i) { return T(static_cast<int>(d) / i); }                     \
inline T& operator*=(T& d, int i) { return d = d * i; }                                      \
inline T& operator/=(T& d, int i) { return d = d / i; }

ENABLE_ADDITION_OPERATORS_ON(Move)
ENABLE_ADDITION_OPERATORS_ON(Piece)
ENABLE_ADDITION_OPERATORS_ON(Score)
ENABLE_ADDITION_OPERATORS_ON(Direction)
ENABLE_ADDITION_OPERATORS_ON(Material)
ENABLE_SCALAR_OPERATORS_ON(Score)

constexpr int rank_of(Move m)
{
    return (m >> BOARD_SIDE_BIT) - BOARD_BOUNDARY;
}

constexpr int file_of(Move m)
{
    return (m & ((1 << BOARD_SIDE_BIT) - 1)) - BOARD_BOUNDARY;
}

constexpr bool is_ok(Move m)
{
    return 0 <= rank_of(m) && rank_of(m) < BOARD_SIDE
        && 0 <= file_of(m) && file_of(m) < BOARD_SIDE;
}

constexpr Move make_move(int r, int f)
{
    return Move(((r + BOARD_BOUNDARY) << BOARD_SIDE_BIT) + f + BOARD_BOUNDARY);
}

inline int distance_between(Move m1, Move m2)
{
    return std::max(abs(rank_of(m1) - rank_of(m2)), abs(file_of(m1) - file_of(m2)));
}

constexpr Piece operator~(Piece c)
{
    return Piece(c ^ WHITE);
}

constexpr Score vcx_in(int ply)
{
    return SCORE_VCX - ply;
}

constexpr Score vcxed_in(int ply)
{
    return -SCORE_VCX + ply;
}

constexpr Direction operator~(Direction d)
{
    return d == D_RANK ? D_FILE
         : d == D_FILE ? D_RANK
         : d == D_MDIAG ? D_ADIAG
         : d == D_ADIAG ? D_MDIAG : DIRECTION_NB;
}

template <typename T> inline void set_bit(T &tar, int ind)
{
    tar |= 1u << ind;
}

template <typename T> inline void reset_bit(T &tar, int ind)
{
    tar &= ~(1u << ind);
}

template <typename T> inline T get_bits(T tar, int begin, int end)
{
    return (tar >> begin) & ((1u << (end - begin)) - 1);
}

inline std::ostream &operator<<(std::ostream &os, Move m)
{
    std::cout << static_cast<char>('a' + file_of(m)) << 15 - rank_of(m);
    return os;
}

inline std::ostream &operator<<(std::ostream &os, Piece p)
{
    std::cout << ((p == BLACK) ? "BLACK"
                : (p == WHITE) ? "WHITE" : "ERROR");
    return os;
}
