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

#include <algorithm>

#include "../pentazen/misc.h"

#define ENGINE_NAME "PentaZen"
#define ENGINE_VERSION "0.4.17"
#define ENGINE_AUTHOR "Sun Yuliang"

#define BOARD_SIDE_EQUALS_15
// #define BOARD_SIDE_EQUALS_20

// Search and board constants
constexpr bool OUTPUT_MESSAGE = 1;
#ifdef BOARD_SIDE_EQUALS_20
constexpr int BOARD_SIDE = 20;
constexpr int TT_SIZE = 128;
#endif
#ifdef BOARD_SIDE_EQUALS_15
constexpr int BOARD_SIDE = 15;
constexpr int TT_SIZE = 256;
#endif
constexpr int BOARD_SIDE_BIT = 5;
constexpr int BOARD_SIDE_CAPACITY = 1 << BOARD_SIDE_BIT;
constexpr int BOARD_BOUNDARY = 4;
constexpr int STACK_SIZE = BOARD_SIDE * BOARD_SIDE + 1;
constexpr int VECTOR_SIZE = BOARD_SIDE * 6 - 2;

typedef uint64_t ZobristKey;

static_assert(sizeof(int) == sizeof(int32_t), "int should be 32 bits");

enum PZRule {
  PZ_FREESTYLE = 0,
  PZ_STANDARD = 1,
  PZ_RENJU = 4,
};

enum PZMove : uint16_t {
  PZ_MOVE_NONE = 0,  // must be 0
  PZ_MOVE_SIZE = BOARD_SIDE * BOARD_SIDE,
  PZ_MOVE_CAPACITY = BOARD_SIDE_CAPACITY * BOARD_SIDE_CAPACITY,
};

// BLACK refers to the first move side, not necessary to be black.
enum PZPiece {
  PZ_BLACK = 0,
  PZ_WHITE = 1,
  PZ_PIECE_NUM = 2,
  PZ_EMPTY = 2,
  PZ_PIECE_OUT = 3,
  PZ_PIECE_DRAW = 4,
  PZ_PIECE_NONE = 5,
};

enum PZDirection {
  PZ_RANK,
  PZ_ADIAG,
  PZ_FILE,
  PZ_MDIAG,
  PZ_DIRECTION_NUM = 4,
};

enum PZMaterial {
  PZ_C6,
  PZ_C5,
  PZ_F4,
  PZ_B4,
  PZ_F3,
  PZ_B3,
  PZ_F2,
  PZ_B2,
  PZ_F1,
  PZ_B1,
  PZ_MATERIAL_NUM = 10,
  PZ_MATERIAL_NONE = 15,
};

enum Score : int16_t {
  SCORE_ZERO = 0,
  SCORE_DRAW = 0,
  SCORE_WIN = 32000,
  SCORE_INF = 32001,
  SCORE_NONE = 32002,
  SCORE_WIN_THRESHOLD = SCORE_WIN - STACK_SIZE,

  B4Score = 364,
  F3Score = 364,
  B3Score = 99,
  F2Score = 99,
  B2Score = 29,
  F1Score = 31,
  B1Score = 8,

  B4SeeScore = 2048,
  F3SeeScore = 2048,
  B3SeeScore = 256,
  F2SeeScore = 256,
  B2SeeScore = 16,
  F1SeeScore = 16,
  B1SeeScore = 1,

  SEE_THRESHOLD = 12,
  BONUS_F3D = 1024,
  BONUS_REFUTATION = 1536,
};

enum Bound : uint8_t {
  BOUND_NONE = 0,
  BOUND_UPPER = 1,
  BOUND_LOWER = 2,
  BOUND_EXACT = BOUND_UPPER | BOUND_LOWER,
};

enum Depth : int8_t {
  DEPTH_ZERO = 0,
  DEPTH_ITERATIVE_MIN = 1,
  DEPTH_ITERATIVE_MAX = 100,
  DEPTH_MAX = 120,
  DEPTH_NUM = DEPTH_MAX + 1,
  DEPTH_NONE = 127,
};

constexpr int D[4] = {
  1,                          // right
  (1 << BOARD_SIDE_BIT) - 1,  // down left
  (1 << BOARD_SIDE_BIT),      // down
  (1 << BOARD_SIDE_BIT) + 1,  // down right
};

constexpr int N2[16] = {
  -D[3] - D[3],
  -D[2] - D[2],
  -D[1] - D[1],
  -D[3],
  -D[2],
  -D[1],
  -D[0] - D[0],
  -D[0],
  D[0],
  D[0] + D[0],
  D[1],
  D[2],
  D[3],
  D[1] + D[1],
  D[2] + D[2],
  D[3] + D[3],
};

constexpr int N3[32] = {
  -D[3] - D[3] - D[3],
  -D[2] - D[2] - D[2],
  -D[1] - D[1] - D[1],
  -D[3] - D[3],
  -D[3] - D[2],
  -D[2] - D[2],
  -D[2] - D[1],
  -D[1] - D[1],
  -D[3] - D[0],
  -D[3],
  -D[2],
  -D[1],
  -D[1] + D[0],
  -D[0] - D[0] - D[0],
  -D[0] - D[0],
  -D[0],
  D[0],
  D[0] + D[0],
  D[0] + D[0] + D[0],
  D[1] - D[0],
  D[1],
  D[2],
  D[3],
  D[3] + D[0],
  D[1] + D[1],
  D[1] + D[2],
  D[2] + D[2],
  D[3] + D[2],
  D[3] + D[3],
  D[1] + D[1] + D[1],
  D[2] + D[2] + D[2],
  D[3] + D[3] + D[3],
};

constexpr int N4[32] = {
  -D[3] - D[3] - D[3] - D[3],
  -D[2] - D[2] - D[2] - D[2],
  -D[1] - D[1] - D[1] - D[1],
  -D[3] - D[3] - D[3],
  -D[2] - D[2] - D[2],
  -D[1] - D[1] - D[1],
  -D[3] - D[3],
  -D[2] - D[2],
  -D[1] - D[1],
  -D[3],
  -D[2],
  -D[1],
  -D[0] - D[0] - D[0] - D[0],
  -D[0] - D[0] - D[0],
  -D[0] - D[0],
  -D[0],
  D[0],
  D[0] + D[0],
  D[0] + D[0] + D[0],
  D[0] + D[0] + D[0] + D[0],
  D[1],
  D[2],
  D[3],
  D[1] + D[1],
  D[2] + D[2],
  D[3] + D[3],
  D[1] + D[1] + D[1],
  D[2] + D[2] + D[2],
  D[3] + D[3] + D[3],
  D[1] + D[1] + D[1] + D[1],
  D[2] + D[2] + D[2] + D[2],
  D[3] + D[3] + D[3] + D[3],
};

#define ENABLE_ADDITION_OPERATORS_ON(T) \
  constexpr T operator+(T d1, T d2) { return static_cast<T>(static_cast<int>(d1) + static_cast<int>(d2)); } \
  constexpr T operator-(T d1, T d2) { return static_cast<T>(static_cast<int>(d1) - static_cast<int>(d2)); } \
  constexpr T operator+(T d, int i) { return static_cast<T>(static_cast<int>(d) + i); } \
  constexpr T operator-(T d, int i) { return static_cast<T>(static_cast<int>(d) - i); } \
  constexpr T operator-(T d) { return static_cast<T>(-static_cast<int>(d)); } \
  inline T& operator+=(T& d1, T d2) { return d1 = d1 + d2; } \
  inline T& operator-=(T& d1, T d2) { return d1 = d1 - d2; } \
  inline T& operator+=(T& d, int i) { return d = d + i; } \
  inline T& operator-=(T& d, int i) { return d = d - i; } \
  inline T& operator++(T& d) { return d = d + 1; } \
  inline T& operator--(T& d) { return d = d - 1; }

#define ENABLE_SCALAR_OPERATORS_ON(T) \
  constexpr T operator*(T d, int i) { return static_cast<T>(static_cast<int>(d) * i); } \
  constexpr T operator*(int i, T d) { return static_cast<T>(static_cast<int>(d) * i); } \
  constexpr T operator/(T d, int i) { return static_cast<T>(static_cast<int>(d) / i); } \
  inline T& operator*=(T& d, int i) { return d = d * i; } \
  inline T& operator/=(T& d, int i) { return d = d / i; }

#define ENABLE_FLOAT_OPERATORS_ON(T) \
  constexpr T operator*(T d, double i) { return static_cast<T>(static_cast<int>(static_cast<double>(d) * i)); } \
  constexpr T operator/(T d, double i) { return static_cast<T>(static_cast<int>(static_cast<double>(d) / i)); } \
  inline T& operator*=(T& d, double i) { return d = d * i; } \
  inline T& operator/=(T& d, double i) { return d = d / i; }

ENABLE_ADDITION_OPERATORS_ON(PZMove)
ENABLE_ADDITION_OPERATORS_ON(PZPiece)
ENABLE_ADDITION_OPERATORS_ON(PZMaterial)
ENABLE_ADDITION_OPERATORS_ON(PZDirection)
ENABLE_ADDITION_OPERATORS_ON(Score)
ENABLE_ADDITION_OPERATORS_ON(Depth)
ENABLE_SCALAR_OPERATORS_ON(Score)
ENABLE_SCALAR_OPERATORS_ON(Depth)
ENABLE_FLOAT_OPERATORS_ON(Score)

inline std::string engine_info() {
  return std::string("MESSAGE ") + ENGINE_NAME + " " + ENGINE_VERSION + " by " + ENGINE_AUTHOR;
}

constexpr int rank_of(PZMove m) {
  return (m >> BOARD_SIDE_BIT) - BOARD_BOUNDARY;
}

constexpr int file_of(PZMove m) {
  return (m & ((1 << BOARD_SIDE_BIT) - 1)) - BOARD_BOUNDARY;
}

constexpr PZMove make_move(int r, int f) {
  return PZMove(((r + BOARD_BOUNDARY) << BOARD_SIDE_BIT) + f + BOARD_BOUNDARY);
}

inline int distance_between(PZMove m1, PZMove m2) {
  return std::max(abs(rank_of(m1) - rank_of(m2)), abs(file_of(m1) - file_of(m2)));
}

constexpr PZPiece operator~(PZPiece c) {
  return PZPiece(c ^ PZ_WHITE);
}

constexpr PZDirection operator~(PZDirection d) {
  return d == PZ_RANK    ? PZ_FILE
         : d == PZ_FILE  ? PZ_RANK
         : d == PZ_MDIAG ? PZ_ADIAG
         : d == PZ_ADIAG ? PZ_MDIAG
                         : PZ_DIRECTION_NUM;
}

constexpr bool is_ok(PZMove m) {
  return 0 <= rank_of(m) && rank_of(m) < BOARD_SIDE && 0 <= file_of(m) && file_of(m) < BOARD_SIDE;
}

constexpr bool is_ok(Score s) {
  return -SCORE_INF < s && s < SCORE_INF;
}

template<typename T>
inline void set_bit(T& a, int ind) {
  a |= 1u << ind;
}

template<typename T>
inline void reset_bit(T& a, int ind) {
  a &= ~(1u << ind);
}

template<typename T>
inline T get_bits(T a, int begin, int end) {
  return (a >> begin) & ((1u << (end - begin)) - 1);
}

inline std::ostream& operator<<(std::ostream& os, PZMove m) {
  m != PZ_MOVE_NONE ? std::cout << char('a' + file_of(m)) << BOARD_SIDE - rank_of(m) : std::cout << "NONE";
  return os;
}

inline std::ostream& operator<<(std::ostream& os, const PZPiece p) {
  std::cout << (p == PZ_BLACK ? "PZ_BLACK" : p == PZ_WHITE ? "PZ_WHITE" : "ERROR_PIECE");
  return os;
}

inline std::ostream& operator<<(std::ostream& os, const PZDirection d) {
  std::cout
    << (d == PZ_RANK    ? "RANK"
        : d == PZ_FILE  ? "FILE"
        : d == PZ_MDIAG ? "MDIAG"
        : d == PZ_ADIAG ? "ADIAG"
                        : "ERROR_DIRECTION");
  return os;
}
