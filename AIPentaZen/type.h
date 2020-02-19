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

#include <ctime>
#include <stdint.h>

#define FREESTYLE_MAIN_TABLE   0

// Board size constants
constexpr int BOARD_SIDE          = 15;
constexpr int BOARD_SIDE_BIT      = 5;
constexpr int BOARD_SIDE_CAPACITY = 1 << BOARD_SIDE_BIT;
constexpr int BOARD_CAPACITY      = BOARD_SIDE_CAPACITY * BOARD_SIDE_CAPACITY;
constexpr int BOARD_BOUNDARY      = 4;
constexpr int MAX_MOVE_SIZE       = BOARD_SIDE * BOARD_SIDE;
constexpr int MAX_STACK_SIZE      = MAX_MOVE_SIZE + 1;

// Search constants
constexpr int MAX_PLY             = 128;

typedef uint16_t Move;
typedef int16_t  Score;
typedef long     Time;

// BLACK refers to the first move side, not necessary to be black.
// Same as WHITE.
enum Piece {
    EMPTY         = 0,
    BLACK         = 1,
    WHITE         = 2,
    PIECE_INVALID = 3
};

enum Value {
    VALUE_ZERO      = 0,
    VALUE_DRAW      = 0,
    VALUE_KNOWN_WIN = 10000,
    VALUE_VCX       = 32000,
    VALUE_INFINITE  = 32001,
    VALUE_INVALID   = 32002,

    VALUE_VCX_IN_MAX_PLY   =  VALUE_VCX - 2 * MAX_PLY,
    VALUE_VCXED_IN_MAX_PLY = -VALUE_VCX + 2 * MAX_PLY,
};

#define ENABLE_ADDITION_OPERATORS_ON(T)                                                                   \
constexpr T operator+(T d1, T d2) { return static_cast<T>(static_cast<int>(d1) + static_cast<int>(d2)); } \
constexpr T operator-(T d1, T d2) { return static_cast<T>(static_cast<int>(d1) - static_cast<int>(d2)); } \
constexpr T operator+(T d, int i) { return static_cast<T>(static_cast<int>(d) + i); }                     \
constexpr T operator-(T d, int i) { return static_cast<T>(static_cast<int>(d) - i); }                     \
constexpr T operator-(T d)        { return static_cast<T>(-static_cast<int>(d)); }                        \
inline T& operator+=(T& d1, T d2) { return d1 = d1 + d2; }                                                \
inline T& operator-=(T& d1, T d2) { return d1 = d1 - d2; }                                                \
inline T& operator+=(T& d, int i) { return d = d + i; }                                                   \
inline T& operator-=(T& d, int i) { return d = d - i; }                                                   \
inline T& operator++(T& d)        { return d = d + 1; }                                                   \
inline T& operator--(T& d)        { return d = d - 1; }

#define ENABLE_SCALAR_OPERATORS_ON(T)                                                                     \
constexpr T operator*(T d, int i) { return static_cast<T>(static_cast<int>(d) * i); }                     \
constexpr T operator/(T d, int i) { return static_cast<T>(static_cast<int>(d) / i); }                     \
inline T& operator*=(T& d, int i) { return d = d * i; }                                                   \
inline T& operator/=(T& d, int i) { return d = d / i; }

ENABLE_ADDITION_OPERATORS_ON(Piece)
ENABLE_ADDITION_OPERATORS_ON(Value)
ENABLE_SCALAR_OPERATORS_ON(Value)

constexpr int rank_of(const Move m)
{
    return (m >> BOARD_SIDE_BIT) - BOARD_BOUNDARY;
}

constexpr int file_of(const Move m)
{
    return (m & ((1 << BOARD_SIDE_BIT) - 1)) - BOARD_BOUNDARY;
}

constexpr Move make_move(const int r, const int f)
{
    return ((r + BOARD_BOUNDARY) << BOARD_SIDE_BIT) + f + BOARD_BOUNDARY;
}

constexpr Piece operator~(const Piece c)
{
    return static_cast<Piece>(c ^ PIECE_INVALID);
}

constexpr Score vcx_in(const int ply)
{
    return VALUE_VCX - ply;
}

constexpr Score vcxed_in(const int ply)
{
    return -VALUE_VCX + ply;
}

constexpr bool in_board(const Move m)
{
    return 0 <= rank_of(m) && rank_of(m) < BOARD_SIDE
        && 0 <= file_of(m) && file_of(m) < BOARD_SIDE;
}

inline Time get_ms()
{
    return clock() * 1000 / CLOCKS_PER_SEC;
}
