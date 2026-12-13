#pragma once

#include "eval/pattern_format.h"

#include <cassert>
#include <span>

namespace PentaZen {

/// Borrows the executable's immutable pattern data for the process lifetime.
class Patterns {
public:
    Patterns();

    [[nodiscard]] const PatternRow&
    lookup(Rule rule, Color color, unsigned bits, int length) const noexcept {
        assert(supported(rule) && length >= 0 && length <= BOARD_SIDE && bits < (1u << length));
        const bool exact = rule == Rule::Standard || (rule == Rule::Renju && color == Color::Black);
        return rows_[pattern_index(bits, length) + (exact ? ROW_COUNT : 0)];
    }

private:
    std::span<const PatternRow> rows_;
};

}  // namespace PentaZen
