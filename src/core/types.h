#pragma once

#include <algorithm>
#include <array>
#include <cassert>
#include <concepts>
#include <cstdint>
#include <cstdlib>
#include <ostream>

namespace PentaZen {

inline constexpr int BOARD_SIDE = PENTAZEN_BOARD_SIZE;
static_assert(BOARD_SIDE == 15 || BOARD_SIDE == 20);
inline constexpr int DEFAULT_HASH_MB = BOARD_SIDE == 15 ? 256 : 128;

// A four-cell wall lets a move generator step along any ray without wrapping.
constexpr int BOARD_SIDE_BIT      = 5;
constexpr int BOARD_SIDE_CAPACITY = 1 << BOARD_SIDE_BIT;
constexpr int BOARD_BOUNDARY      = 4;
constexpr int STACK_SIZE          = BOARD_SIDE * BOARD_SIDE + 1;
constexpr int VECTOR_SIZE         = BOARD_SIDE * 6 - 2;

static_assert(BOARD_SIDE + 2 * BOARD_BOUNDARY <= BOARD_SIDE_CAPACITY);
using ZobristKey = uint64_t;

static_assert(sizeof(int) == sizeof(int32_t), "int should be 32 bits");

enum Rule {
    FREESTYLE = 0,
    STANDARD  = 1,
    RENJU     = 4,
};

enum Move : uint16_t {
    MOVE_NONE     = 0,  // must be 0
    MOVE_SIZE     = BOARD_SIDE * BOARD_SIDE,
    MOVE_CAPACITY = BOARD_SIDE_CAPACITY * BOARD_SIDE_CAPACITY,
};

// The opening side is Black, regardless of which player sent the position.
enum Piece : uint8_t {
    BLACK      = 0,
    WHITE      = 1,
    PIECE_NUM  = 2,
    EMPTY      = 2,
    PIECE_OUT  = 3,
    PIECE_DRAW = 4,
    PIECE_NONE = 5,
};

enum Direction : uint8_t {
    D_RANK,
    D_ADIAG,
    D_FILE,
    D_MDIAG,
    DIRECTION_NUM = 4,
};

// Pattern codes are part of the generated table format. C is a complete
// line, F an open threat and B a blocked threat. The digit counts stones.
enum Material : uint8_t {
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
    MATERIAL_NUM  = 10,
    MATERIAL_NONE = 15,
};

enum Score : int16_t {
    SCORE_ZERO          = 0,
    SCORE_DRAW          = 0,
    SCORE_WIN           = 32000,
    SCORE_INF           = 32001,
    SCORE_NONE          = 32002,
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

    SEE_THRESHOLD    = 12,
    BONUS_F3D        = 1024,
    BONUS_REFUTATION = 1536,
};

enum Bound : uint8_t {
    BOUND_NONE  = 0,
    BOUND_UPPER = 1,
    BOUND_LOWER = 2,
    BOUND_EXACT = BOUND_UPPER | BOUND_LOWER,
};

enum Depth : int16_t {
    DEPTH_ZERO          = 0,
    DEPTH_ITERATIVE_MIN = 1,
    DEPTH_ITERATIVE_MAX = 100,
    DEPTH_MAX           = 120,
    DEPTH_NUM           = DEPTH_MAX + 1,
    DEPTH_NONE          = 127,
};

inline constexpr int D[4] = {
    1,                          // right
    (1 << BOARD_SIDE_BIT) - 1,  // down left
    (1 << BOARD_SIDE_BIT),      // down
    (1 << BOARD_SIDE_BIT) + 1,  // down right
};

constexpr int NEIGHBORS[16] = {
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

constexpr int OPENING_NEIGHBORS[32] = {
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

constexpr int FOUR_RAYS[32] = {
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

// Only the engine's index and score types support arithmetic. Keep promotions
// explicit at the representation boundary (in particular for search depths).
template<typename T>
concept Index = std::same_as<T, Move> || std::same_as<T, Material> || std::same_as<T, Piece>
             || std::same_as<T, Direction> || std::same_as<T, Score> || std::same_as<T, Depth>;

template<Index T>
constexpr T operator+(T x, int n) {
    return static_cast<T>(int(x) + n);
}
template<Index T>
constexpr T operator-(T x, int n) {
    return static_cast<T>(int(x) - n);
}
template<Index T>
constexpr T& operator++(T& x) {
    return x = x + 1;
}
template<Index T>
constexpr T& operator--(T& x) {
    return x = x - 1;
}
template<Index T>
constexpr T& operator+=(T& x, int n) {
    return x = x + n;
}
template<Index T>
constexpr T& operator-=(T& x, int n) {
    return x = x - n;
}
constexpr Score operator-(Score s) {
    return Score(-int(s));
}
constexpr Score operator/(Score s, int n) {
    return Score(int(s) / n);
}
constexpr Depth operator/(Depth d, int n) {
    return Depth(int(d) / n);
}
constexpr Score& operator*=(Score& s, double factor) {
    return s = Score(int(int(s) * factor));
}

constexpr int rank_of(Move m) {
    return (m >> BOARD_SIDE_BIT) - BOARD_BOUNDARY;
}

constexpr int file_of(Move m) {
    return (m & ((1 << BOARD_SIDE_BIT) - 1)) - BOARD_BOUNDARY;
}

constexpr Move make_move(int r, int f) {
    return Move(((r + BOARD_BOUNDARY) << BOARD_SIDE_BIT) + f + BOARD_BOUNDARY);
}

inline int distance_between(Move m1, Move m2) {
    return std::max(abs(rank_of(m1) - rank_of(m2)), abs(file_of(m1) - file_of(m2)));
}

constexpr Piece operator~(Piece c) {
    return Piece(c ^ WHITE);
}

constexpr bool is_ok(Move m) {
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

inline std::ostream& operator<<(std::ostream& os, Move m) {
    if (m == MOVE_NONE)
        return os << "NONE";
    return os << char('a' + rank_of(m)) << file_of(m) + 1;
}

inline std::ostream& operator<<(std::ostream& os, Piece piece) {
    return os << (piece == BLACK ? "BLACK" : piece == WHITE ? "WHITE" : "EMPTY");
}

}  // namespace PentaZen
