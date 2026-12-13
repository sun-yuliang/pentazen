#pragma once

#include "core/types.h"
#include "test.h"

#include <algorithm>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

namespace PentaZen::Tests {

/// Fixture coordinates are offsets from the selected origin. Preserve the
/// recorded order, including moves that fall outside the normal opening area.
[[nodiscard]] inline std::vector<Move> parse_opening(std::string row, Move origin = CENTER) {
    std::replace(row.begin(), row.end(), ',', ' ');
    std::istringstream line(row);
    std::vector<Move>  moves;
    int                x;
    int                y;
    while (line >> x)
    {
        PENTAZEN_CHECK(line >> y);
        const Move move{origin.x() + x, origin.y() + y};
        PENTAZEN_CHECK(move.valid());
        moves.push_back(move);
    }
    PENTAZEN_CHECK(line.eof() && !moves.empty());
    return moves;
}

[[nodiscard]] inline std::vector<Move> opening_at(int lineNumber, Move origin = CENTER) {
    std::ifstream input("openings.txt");
    std::string   row;
    for (int i = 0; i < lineNumber; ++i)
        PENTAZEN_CHECK(std::getline(input, row));
    return parse_opening(row, origin);
}

}  // namespace PentaZen::Tests
