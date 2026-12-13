#pragma once

#include "core/types.h"

#include <algorithm>
#include <array>

namespace PentaZen {

inline constexpr auto ALL_MOVES = [] {
    std::array<Move, BOARD_CELLS> moves{};
    for (int x = 0; x < BOARD_SIDE; ++x)
        for (int y = 0; y < BOARD_SIDE; ++y)
            moves[x * BOARD_SIDE + y] = Move{x, y};
    return moves;
}();

inline constexpr int LINE_COUNT      = 6 * BOARD_SIDE - 2;
inline constexpr int DIRECTION_COUNT = 4;

struct LineLocation {
    int id;
    int offset;
    int length;
    int stride;
};

using CrossingLines = std::array<LineLocation, DIRECTION_COUNT>;

/// Number the two straight families first, then the diagonals by their
/// starting point along the top edge followed by the corresponding side edge.
[[nodiscard]] constexpr CrossingLines lines_through(Move move) noexcept {
    const int x          = move.x();
    const int y          = move.y();
    const int last       = BOARD_SIDE - 1;
    const int downRight  = y >= x ? y - x : last + x - y;
    const int downLeft   = x + y;
    const int rightStart = std::min(x, y);
    const int leftStart  = std::min(x, last - y);
    // Keep the historical traversal order when several lines supply a defense.
    return {{
        {x, y, BOARD_SIDE, 1},
        {4 * BOARD_SIDE - 1 + downLeft,
         leftStart,
         leftStart + std::min(last - x, y) + 1,
         BOARD_STRIDE - 1},
        {BOARD_SIDE + y, x, BOARD_SIDE, BOARD_STRIDE},
        {2 * BOARD_SIDE + downRight,
         rightStart,
         rightStart + std::min(last - x, last - y) + 1,
         BOARD_STRIDE + 1},
    }};
}

inline constexpr auto CROSSINGS = [] {
    std::array<CrossingLines, PADDED_CELLS> lines{};
    for (const Move move : ALL_MOVES)
        lines[move.index()] = lines_through(move);
    return lines;
}();

/// Iterate offsets in increasing packed index order. Equal scores keep the
/// first move encountered, so changing enumeration order changes the search.
template<int Radius, int SquareRadius = 0>
consteval auto neighbor_offsets() {
    static_assert(Radius <= BOARD_PADDING && SquareRadius <= Radius);
    constexpr int COUNT = 8 * (Radius - SquareRadius) + 4 * SquareRadius * (SquareRadius + 1);
    std::array<int, COUNT> offsets{};
    int                    index = 0;
    for (int x = -Radius; x <= Radius; ++x)
    {
        for (int y = -Radius; y <= Radius; ++y)
        {
            if (x == 0 && y == 0)
                continue;
            const bool inSquare =
                -SquareRadius <= x && x <= SquareRadius && -SquareRadius <= y && y <= SquareRadius;
            if (inSquare || !x || !y || x == y || x == -y)
                offsets[index++] = x * BOARD_STRIDE + y;
        }
    }
    return offsets;
}

inline constexpr auto NEIGHBORS         = neighbor_offsets<2>();
inline constexpr auto OPENING_NEIGHBORS = neighbor_offsets<3, 2>();
inline constexpr auto FOUR_RAYS         = neighbor_offsets<4>();

}  // namespace PentaZen
