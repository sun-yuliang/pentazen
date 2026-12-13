#pragma once

#include <algorithm>
#include <array>
#include <compare>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <ostream>

namespace PentaZen {

using ZobristKey = std::uint64_t;
using Score      = std::int32_t;

inline constexpr int BOARD_SIDE    = PENTAZEN_BOARD_SIZE;
inline constexpr int BOARD_CELLS   = BOARD_SIDE * BOARD_SIDE;
inline constexpr int BOARD_STRIDE  = 32;
inline constexpr int BOARD_PADDING = 4;
inline constexpr int PADDED_CELLS  = BOARD_STRIDE * BOARD_STRIDE;
static_assert(BOARD_SIDE == 15 || BOARD_SIDE == 20);
static_assert(BOARD_SIDE + 2 * BOARD_PADDING <= BOARD_STRIDE);

enum class Rule : std::uint8_t {
    Freestyle = 0,
    Standard  = 1,
    Renju     = 4,
};

[[nodiscard]] constexpr bool supported(Rule rule) noexcept {
    return rule == Rule::Freestyle
        || (BOARD_SIDE == 15 && (rule == Rule::Standard || rule == Rule::Renju));
}

enum class Color : std::uint8_t {
    Black,
    White,
};

inline constexpr std::array COLORS{Color::Black, Color::White};

[[nodiscard]] constexpr std::size_t color_index(Color color) noexcept {
    return static_cast<std::size_t>(color);
}

[[nodiscard]] constexpr Color opposite(Color color) noexcept {
    return color == Color::Black ? Color::White : Color::Black;
}

enum class Cell : std::uint8_t {
    Black,
    White,
    Empty,
    Wall,
};

[[nodiscard]] constexpr Cell stone(Color color) noexcept {
    return color == Color::Black ? Cell::Black : Cell::White;
}

/// A default move means no move. The first protocol coordinate is the high
/// part of the index, preserving the original move order and Zobrist keys.
class Move {
public:
    constexpr Move() noexcept = default;
    constexpr Move(int x, int y) noexcept :
        index_(
            on_board(x) && on_board(y)
                ? static_cast<std::uint16_t>((x + BOARD_PADDING) * BOARD_STRIDE + y + BOARD_PADDING)
                : 0) {}

    [[nodiscard]] constexpr int index() const noexcept { return index_; }
    [[nodiscard]] constexpr int x() const noexcept { return index_ / BOARD_STRIDE - BOARD_PADDING; }
    [[nodiscard]] constexpr int y() const noexcept { return index_ % BOARD_STRIDE - BOARD_PADDING; }
    [[nodiscard]] constexpr bool valid() const noexcept { return on_board(x()) && on_board(y()); }

    /// A step of up to four squares from a playable point may land in the wall.
    [[nodiscard]] constexpr Move offset(int delta) const noexcept {
        Move result;
        result.index_ = static_cast<std::uint16_t>(index_ + delta);
        return result;
    }

    auto operator<=>(const Move&) const = default;

private:
    static constexpr bool on_board(int coordinate) noexcept {
        return coordinate >= 0 && coordinate < BOARD_SIDE;
    }

    std::uint16_t index_ = 0;
};

static_assert(sizeof(Move) == 2);
inline constexpr Move CENTER{BOARD_SIDE / 2, BOARD_SIDE / 2};

[[nodiscard]] inline int distance_between(Move first, Move second) noexcept {
    return std::max(std::abs(first.x() - second.x()), std::abs(first.y() - second.y()));
}

inline std::ostream& operator<<(std::ostream& out, Move move) {
    if (!move.valid())
        return out << "NONE";
    return out << static_cast<char>('a' + move.x()) << move.y() + 1;
}

}  // namespace PentaZen
