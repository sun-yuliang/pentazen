#pragma once

#include "core/types.h"

#include <span>

namespace PentaZen {

// Each unopposed segment has one occupancy bit per cell. The first 2^n - 1
// rows cover all shorter segments, including the empty segment.
constexpr unsigned pattern_index(unsigned bits, int length) {
    return (1u << length) - 1 + bits;
}

inline constexpr unsigned ROW_COUNT   = pattern_index(0, BOARD_SIDE + 1);
inline constexpr unsigned TABLE_COUNT = BOARD_SIDE == 15 ? 2 : 1;
using PatternRow                      = std::array<uint32_t, BOARD_SIDE + 1>;
static_assert(sizeof(PatternRow) == sizeof(uint32_t) * (BOARD_SIDE + 1));

// The first word packs up to eight material codes, then one word per cell
// describes which threats are created or lost by either player's move.
namespace Effect {
// Bits 0..9 record gains when we fill the cell. For the seven non-terminal
// shapes B4..B1 we also store losses and both effects of an opponent block.
constexpr int      SHAPES     = MATERIAL_NUM - B4;
constexpr int      OWN_LOSS   = SHAPES;
constexpr int      BLOCK_GAIN = 2 * SHAPES;
constexpr int      BLOCK_LOSS = 3 * SHAPES;
constexpr uint32_t VCF        = 1u << 31;
static_assert(B1 + BLOCK_LOSS == 30);
}  // namespace Effect

class Patterns {
public:
    Patterns();
    const PatternRow& lookup(Rule rule, Piece color, unsigned bits, int length) const {
        const bool exact = rule == STANDARD || (rule == RENJU && color == BLACK);
        assert(!exact || BOARD_SIDE == 15);
        return rows_[pattern_index(bits, length) + (exact ? ROW_COUNT : 0)];
    }

private:
    std::span<const PatternRow> rows_;
};

}  // namespace PentaZen
