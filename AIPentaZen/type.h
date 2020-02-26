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
#include <stdint.h>

#define FREESTYLE_MAIN_TABLE         0

// Board size constants
constexpr int BOARD_SIDE           = 15;
constexpr int BOARD_SIDE_BIT       = 5;
constexpr int BOARD_SIDE_CAPACITY  = 1 << BOARD_SIDE_BIT;
constexpr int BOARD_BOUNDARY       = 4;
constexpr int STACK_SIZE           = BOARD_SIDE * BOARD_SIDE + 1;
constexpr int VECTOR_SIZE          = BOARD_SIDE * 6 - 2;

// Search constants
constexpr int MAX_PLY              = 128;

// Display options
constexpr int DISPLAY_BOARD        = 1;
constexpr int DISPLAY_PIECE_LIST   = 1;
constexpr int DISPLAY_SIDE_TO_MOVE = 1;
constexpr int DISPLAY_MATERIAL     = 1;

// Direction constants
constexpr int D[4] = {
    1,                            // right
    (1 << BOARD_SIDE_BIT) - 1,    // down left
    (1 << BOARD_SIDE_BIT),        // down
    (1 << BOARD_SIDE_BIT) + 1,    // down right
};

enum Move : uint16_t {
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

enum Score : int {
    SCORE_NULL      = 0,
    SCORE_DRAW      = 0,
    SCORE_KNOWN_WIN = 10000,
    SCORE_VCX       = 32000,
    SCORE_INFINITE  = 32001,
    SCORE_INVALID   = 32002,

    SCORE_VCX_IN_MAX_PLY   =  SCORE_VCX - 2 * MAX_PLY,
    SCORE_VCXED_IN_MAX_PLY = -SCORE_VCX + 2 * MAX_PLY,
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
    MATERIAL_NULL = 11,
    MATERIAL_CAPACITY = 5
};

enum MaterialMask {
    C6a = 1,
    F4a = 2,
    B4a = 4,
    F3a = 8,
    B3a = 16,
    F2a = 32,
    B2a = 64,
    F1a = 128,
    B1a = 256,
    B4d = 512,
    F3d = 1024,
    B3d = 2048,
    F2d = 4096,
    B2d = 8192,
    F1d = 16384,
    B1d = 32768,
    MATERIAL_MASK_NB = 16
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

ENABLE_ADDITION_OPERATORS_ON(Move)
ENABLE_ADDITION_OPERATORS_ON(Piece)
ENABLE_ADDITION_OPERATORS_ON(Score)
ENABLE_ADDITION_OPERATORS_ON(Direction)
ENABLE_ADDITION_OPERATORS_ON(Material)
ENABLE_ADDITION_OPERATORS_ON(MaterialMask)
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
    return static_cast<Move>(((r + BOARD_BOUNDARY) << BOARD_SIDE_BIT) + f + BOARD_BOUNDARY);
}

inline int distance_between(Move m1, Move m2)
{
    return std::max(abs(rank_of(m1) - rank_of(m2)), abs(file_of(m1) - file_of(m2)));
}

constexpr Piece operator~(Piece c)
{
    return static_cast<Piece>(c ^ WHITE);
}

constexpr Score vcx_in(int ply)
{
    return SCORE_VCX - ply;
}

constexpr Score vcxed_in(int ply)
{
    return -SCORE_VCX + ply;
}

template<typename T> inline void set_bit(T &tar, int a)
{
    tar |= 1u << a;
}

template<typename T> inline void reset_bit(T &tar, int a)
{
    tar &= ~(1u << a);
}

// Inclusive bound index a and b
template<typename T> inline T get_bits(T tar, int a, int b)
{
    return (tar >> a) & ((1u << (b - a + 1)) - 1);
}

inline std::ostream &operator<<(std::ostream &os, Move m)
{
    std::cout << "[" << rank_of(m) << " " << file_of(m) << "]"; 
    return os;
}

inline std::ostream &operator<<(std::ostream &os, Piece p)
{
    std::cout << ((p == BLACK) ? "BLACK"
                : (p == WHITE) ? "WHITE" : "ERROR");
    return os;
}
