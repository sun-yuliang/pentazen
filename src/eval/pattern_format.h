#pragma once

#include "core/types.h"

#include <array>
#include <cstdint>

namespace PentaZen {

// The numeric order is part of the file format and the classifier's priority.
// C denotes a completed line, F an open threat and B a blocked threat.
enum Material : std::uint8_t {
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
};

inline constexpr std::array MATERIALS{C6, C5, F4, B4, F3, B3, F2, B2, F1, B1};
inline constexpr int        MATERIAL_COUNT = static_cast<int>(MATERIALS.size());
inline constexpr unsigned   CODE_BITS      = 4;
inline constexpr unsigned   CODE_END       = (1u << CODE_BITS) - 1;
inline constexpr int        CODES_PER_WORD = 32 / CODE_BITS;

namespace Effect {
// Bits 0..9 are gains. Only B4..B1 have loss and opponent-block fields.
inline constexpr int           SHAPES     = MATERIAL_COUNT - B4;
inline constexpr int           OWN_LOSS   = SHAPES;
inline constexpr int           BLOCK_GAIN = 2 * SHAPES;
inline constexpr int           BLOCK_LOSS = 3 * SHAPES;
inline constexpr std::uint32_t VCF        = 1u << 31;
static_assert(B1 + BLOCK_LOSS == 30);

[[nodiscard]] constexpr std::uint32_t mask(Material shape, int field = 0) noexcept {
    return 1u << (shape + field);
}
}  // namespace Effect

/// Each unopposed segment has one occupancy bit per cell, lowest index first.
/// All shorter lengths including the empty segment occupy the first 2^n - 1 rows.
[[nodiscard]] constexpr unsigned pattern_index(unsigned bits, int length) noexcept {
    return (1u << length) - 1 + bits;
}

inline constexpr unsigned ROW_COUNT   = pattern_index(0, BOARD_SIDE + 1);
inline constexpr unsigned TABLE_COUNT = BOARD_SIDE == 15 ? 2 : 1;

struct PatternRow {
    std::uint32_t                         codes;
    std::array<std::uint32_t, BOARD_SIDE> effects;
};
static_assert(sizeof(PatternRow) == sizeof(std::uint32_t) * (BOARD_SIDE + 1));

}  // namespace PentaZen
