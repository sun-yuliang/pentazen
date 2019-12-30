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
#include <ctime>

constexpr int BOARD_SIZE_BIT = 5;
constexpr int BOARD_SIZE_LEN = 15;
constexpr int MAX_MOVES      = BOARD_SIZE_LEN * BOARD_SIZE_LEN;
constexpr int MAX_PLY        = 128;

typedef uint8_t  u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;
typedef int8_t   i8;
typedef int16_t  i16;
typedef int32_t  i32;
typedef int64_t  i64;

typedef u8  Coordinate;
typedef u16 Move;
typedef i32 Score;
typedef u32 Time;

enum Color {
    EMPTY    = 0,
    BLACK    = 1,
    WHITE    = 2,
    COLOR_NB = 3
};

enum Direction {
    SOUTH = 1 << BOARD_SIZE_BIT,
    NORTH = -SOUTH,
    EAST  = 1, 
    WEST  = -EAST,

    NORTH_EAST = NORTH + EAST,
    SOUTH_EAST = SOUTH + EAST,
    SOUTH_WEST = SOUTH + WEST,
    NORTH_WEST = NORTH + WEST
};

enum Value {
    VALUE_ZERO      = 0,
    VALUE_DRAW      = 0,
    VALUE_KNOWN_WIN = 10000,
    VALUE_VCX       = 32000,
    VALUE_INFINITE  = 32001,
    VALUE_NONE      = 32002,

    VALUE_VCX_IN_MAX_PLY   =  VALUE_VCX - 2 * MAX_PLY,
    VALUE_VCXED_IN_MAX_PLY = -VALUE_VCX + 2 * MAX_PLY,
};

#define ENABLE_ADDITION_OPERATORS_ON(T)                                                                     \
constexpr T operator+(T d1, T d2) { return static_cast<T>(static_cast<int>(d1) + static_cast<int>(d2)); }   \
constexpr T operator-(T d1, T d2) { return static_cast<T>(static_cast<int>(d1) - static_cast<int>(d2)); }   \
constexpr T operator+(int i, T d) { return static_cast<T>(i + static_cast<int>(d)); }                       \
constexpr T operator-(int i, T d) { return static_cast<T>(i - static_cast<int>(d)); }                       \
constexpr T operator+(T d, int i) { return static_cast<T>(static_cast<int>(d) + i); }                       \
constexpr T operator-(T d, int i) { return static_cast<T>(static_cast<int>(d) - i); }                       \
constexpr T operator-(T d)        { return static_cast<T>(-static_cast<int>(d)); }                          \
inline T& operator+=(T& d1, T d2) { return d1 = d1 + d2; }                                                  \
inline T& operator-=(T& d1, T d2) { return d1 = d1 - d2; }                                                  \
inline T& operator+=(T& d, int i) { return d = d + i; }                                                     \
inline T& operator-=(T& d, int i) { return d = d - i; }                                                     \
inline T& operator++(T& d)        { return d = d + 1; }                                                     \
inline T& operator--(T& d)        { return d = d - 1; }                                                     \

#define ENABLE_SCALAR_OPERATORS_ON(T)                                                                       \
constexpr T operator*(int i, T d) { return static_cast<T>(i * static_cast<int>(d)); }                       \
constexpr T operator*(T d, int i) { return static_cast<T>(static_cast<int>(d) * i); }                       \
constexpr T operator/(T d, int i) { return static_cast<T>(static_cast<int>(d) / i); }                       \
inline T& operator*=(T& d, int i) { return d = d * i; }                                                     \
inline T& operator/=(T& d, int i) { return d = d / i; }

ENABLE_ADDITION_OPERATORS_ON(Color)
ENABLE_ADDITION_OPERATORS_ON(Direction)
ENABLE_ADDITION_OPERATORS_ON(Value)
ENABLE_SCALAR_OPERATORS_ON(Direction)
ENABLE_SCALAR_OPERATORS_ON(Value)

constexpr Coordinate rank_of(const Move m)
{
    return m >> BOARD_SIZE_BIT;
}

constexpr Coordinate file_of(const Move m)
{
    return m & ((1 << BOARD_SIZE_BIT) - 1);
}

constexpr Color operator~(const Color c)
{
    return static_cast<Color>(c ^ COLOR_NB);
}

constexpr Score vcx_in(const int ply)
{
    return VALUE_VCX - ply;
}

constexpr Score vcxed_in(const int ply)
{
    return -VALUE_VCX + ply;
}

inline Time get_ms()
{
    return clock() * 1000 / CLOCKS_PER_SEC;
}
