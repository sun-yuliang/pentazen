#pragma once

#include "game/board.h"
#include "test.h"

#include <cstddef>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

namespace PentaZen::Tests {

/// Load an unordered tactical position. X moves first, O moves second,
/// and the single * marks the empty square under test.
[[nodiscard]] inline Move load_diagram(Board& board, Move origin, std::string_view diagram) {
    std::vector<Move>  black;
    std::vector<Move>  white;
    Move               target;
    std::istringstream input{std::string(diagram)};
    std::string        row;
    int                y = origin.y();
    while (std::getline(input, row))
    {
        std::istringstream cells(row);
        int                x = origin.x();
        char               symbol;
        while (cells >> symbol)
        {
            const Move move{x++, y};
            PENTAZEN_CHECK(move.valid());
            if (symbol == 'X')
                black.push_back(move);
            else if (symbol == 'O')
                white.push_back(move);
            else if (symbol == '*')
            {
                PENTAZEN_CHECK(!target.valid());
                target = move;
            }
            else
                PENTAZEN_CHECK(symbol == '.');
        }
        if (x != origin.x())
            ++y;
    }
    PENTAZEN_CHECK(target.valid());
    PENTAZEN_CHECK(black.size() == white.size() || black.size() == white.size() + 1);
    board.reset();
    for (std::size_t i = 0; i < black.size(); ++i)
    {
        board.do_move(black[i]);
        if (i < white.size())
            board.do_move(white[i]);
    }
    return target;
}

}  // namespace PentaZen::Tests
