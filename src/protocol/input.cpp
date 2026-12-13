#include "protocol/input.h"

#include <array>
#include <bitset>
#include <cctype>
#include <cstddef>
#include <istream>
#include <sstream>

namespace PentaZen::Protocol {
namespace {

using Sides = std::array<std::vector<Move>, 2>;

std::optional<std::vector<Move>> order_moves(const Sides& sides, BoardMode mode) {
    const auto ours   = sides[0].size();
    const auto theirs = sides[1].size();
    if (mode == BoardMode::Swap2)
    {
        if constexpr (BOARD_SIDE != 15)
            return std::nullopt;
        if (ours != 0 && ours != 3 && ours != 5)
            return std::nullopt;
        return sides[0];
    }

    // A normal BOARD requests our move. Only an analysis position may
    // contain one extra stone belonging to the engine.
    const auto allowance = mode == BoardMode::Analysis ? 1u : 0u;
    if (theirs > ours + 1 || ours > theirs + allowance)
        return std::nullopt;

    const std::size_t first = theirs > ours ? 1 : 0;
    std::vector<Move> moves;
    moves.reserve(ours + theirs);
    for (std::size_t i = 0; i < ours + theirs; ++i)
        moves.push_back(sides[(first + i) % 2][i / 2]);
    return moves;
}

bool read_stone(std::istream& line, BoardMode mode, Sides& sides, std::bitset<PADDED_CELLS>& seen) {
    const auto move = coordinate(line);
    if (!move || seen[move->index()])
        return false;
    int owner = 1;
    if (mode != BoardMode::Swap2)
    {
        char comma;
        if (!(line >> comma >> owner) || comma != ',' || (owner != 1 && owner != 2))
            return false;
    }
    if (!finished(line))
        return false;

    seen.set(move->index());
    sides[owner - 1].push_back(*move);
    return true;
}

}  // namespace

std::string keyword(std::istream& line) {
    std::string name;
    line >> name;
    for (char& ch : name)
        ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
    return name;
}

bool finished(std::istream& line) {
    line >> std::ws;
    return line.eof();
}

std::optional<Move> coordinate(std::istream& line) {
    char comma;
    int  x;
    int  y;
    if (!(line >> x >> comma >> y) || comma != ',')
        return std::nullopt;
    const Move move{x, y};
    if (!move.valid())
        return std::nullopt;
    return move;
}

std::optional<std::vector<Move>> read_board(std::istream& input, BoardMode mode) {
    Sides                     sides;
    std::bitset<PADDED_CELLS> seen;
    bool                      valid = true;
    std::string               text;
    while (std::getline(input, text))
    {
        std::istringstream line(text);
        line >> std::ws;
        const auto first = line.peek();
        if (first == 'D' || first == 'd')
        {
            if (keyword(line) == "DONE")
            {
                if (!valid || !finished(line))
                    return std::nullopt;
                return order_moves(sides, mode);
            }
            valid = false;
        }
        else if (valid && !read_stone(line, mode, sides, seen))
            valid = false;
    }
    return std::nullopt;
}

}  // namespace PentaZen::Protocol
