#include "eval/pattern_format.h"
#include "generate.h"

#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <ostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace PentaZen {
namespace {

using Counts = std::array<std::uint8_t, MATERIAL_COUNT>;
using Table  = std::vector<Counts>;

constexpr int stones(Material shape) noexcept {
    return shape == C6 ? 6 : 5 - shape / 2;
}

constexpr int ceil_div(int n, int d) noexcept {
    return (n + d - 1) / d;
}

// Under exact-five rules, extending either end of a pattern into an
// adjacent stone would produce an overline.
bool clear_ends(std::string_view line, std::size_t start, std::size_t width) noexcept {
    const auto end = start + width;
    return (start == 0 || line[start - 1] == '0') && (end == line.size() || line[end] == '0');
}

bool has_five(std::string_view line, bool exact) noexcept {
    for (std::size_t i = 0; i + 5 <= line.size(); ++i)
        if (line.substr(i, 5) == "11111" && (!exact || clear_ends(line, i, 5)))
            return true;
    return false;
}

// Count a broken three only once when two of its six-cell windows overlap.
int open_threes(std::string_view line, bool exact) noexcept {
    constexpr std::array<std::string_view, 4> SHAPES{"001110", "010110", "011010", "011100"};
    int                                       count = 0;
    for (std::size_t i = 0; i + 6 <= line.size();)
    {
        const auto window = line.substr(i, 6);
        if ((!exact || clear_ends(line, i, 6)) && std::ranges::find(SHAPES, window) != SHAPES.end())
        {
            ++count;
            i += 4;
        }
        else
            ++i;
    }
    return count;
}

int open_fours(std::string_view line, bool exact) noexcept {
    int count = 0;
    for (std::size_t i = 0; i + 6 <= line.size(); ++i)
        if (line.substr(i, 6) == "011110" && (!exact || clear_ends(line, i, 6)))
            ++count;
    return count;
}

// Promotion to a stronger shape must not sacrifice another threat of equal
// or higher priority. The 2021 classifier treats B4 and F3 as peers.
bool promotes(const Counts& before, const Counts& after, Material shape) {
    const int target = shape - 2;
    if (after[target] <= before[target])
        return false;
    const int last = shape + (shape % 2);
    for (int i = 0; i <= last && i < MATERIAL_COUNT; ++i)
        if (i != shape && i != target && after[i] < before[i])
            return false;
    return true;
}

int weaker_shape(const Table& table, int length, unsigned bits, Material shape) {
    const auto& row    = table[pattern_index(bits, length)];
    const int   radius = (shape - 1) / 2;
    const int   start  = std::max(0, std::countr_zero(bits) - radius);
    const int   end    = std::min(length, static_cast<int>(std::bit_width(bits)) + radius);
    int         count  = 0;
    for (int i = start; i < end; ++i)
    {
        const unsigned filled = bits | (1u << i);
        if (bits != filled && promotes(row, table[pattern_index(filled, length)], shape))
            ++count;
    }
    if (shape == F2)
        return count < 2 ? 0 : ceil_div(count, 4);
    if (shape == F1)
        return count < 3 ? 0 : ceil_div(count, 6);
    const int needed = 5 - stones(shape);
    return count < needed ? 0 : ceil_div(count, needed);
}

// Adding a stone always increases the mask. Descending order therefore
// resolves all promotion dependencies without recursion or a global table.
void classify(Table& table, int length, unsigned bits, Rule rule) {
    auto&       row   = table[pattern_index(bits, length)];
    const bool  exact = rule == Rule::Standard;
    std::string line(length, '0');
    for (int i = 0; i < length; ++i)
        if (bits & (1u << i))
            line[i] = '1';

    int available = std::popcount(bits);
    for (const Material shape : MATERIALS)
    {
        if (available < stones(shape))
            continue;
        int count = 0;
        switch (shape)
        {
            case C6:
                count = exact && line.find("111111") != std::string::npos;
                break;
            case C5:
                count = has_five(line, exact);
                break;
            case F4:
                count = open_fours(line, exact);
                break;
            case F3:
                count = open_threes(line, exact);
                break;
            default:
                count = weaker_shape(table, length, bits, shape);
        }
        row[shape] = static_cast<std::uint8_t>(std::min(count, ceil_div(available, stones(shape))));
        available -= row[shape] * stones(shape);
    }
}

std::uint32_t pack(const Counts& row) {
    std::uint32_t result = 0;
    int           shift  = 0;
    for (const Material shape : MATERIALS)
    {
        for (int i = 0; i < row[shape]; ++i)
        {
            if (shift == 32)
                throw std::logic_error("pattern exceeds eight material codes");
            result |= static_cast<std::uint32_t>(shape) << shift;
            shift += CODE_BITS;
            if (shape <= F4)
                return result | ~CODE_END;
        }
    }
    return shift == 32 ? result : result | (~0u << shift);
}

// The high bit marks a broken-four continuation worth examining in VCF.
// Patterns here are written in increasing board-index order.
bool continuation(unsigned bits, int length, int pos) {
    if (length < 7)
        return false;
    for (int start = std::max(0, pos - 4); start <= std::min(pos - 1, length - 6); ++start)
    {
        const unsigned window = (bits >> start) & 63u;
        const int      offset = pos - start;
        if ((window == 0b011000 && offset == 2) || (window == 0b010100 && offset == 3)
            || (window == 0b001010 && offset == 2)
            || (window == 0b001100 && (offset == 1 || offset == 4))
            || (window == 0b000110 && offset == 3))
            return true;
    }
    return false;
}

std::uint32_t effects(const Table& table, unsigned bits, int length, int pos) {
    if (length < 5 || (bits & (1u << pos)))
        return 0;
    const auto&   before = table[pattern_index(bits, length)];
    const auto&   after  = table[pattern_index(bits | (1u << pos), length)];
    const auto&   left   = table[pattern_index(bits & ((1u << pos) - 1), pos)];
    const auto&   right  = table[pattern_index(bits >> (pos + 1), length - pos - 1)];
    std::uint32_t result = 0;
    for (const Material shape : MATERIALS)
    {
        if (after[shape] > before[shape])
            result |= Effect::mask(shape);
        if (shape < B4)
            continue;
        if (after[shape] < before[shape])
            result |= Effect::mask(shape, Effect::OWN_LOSS);
        if (left[shape] + right[shape] > before[shape])
            result |= Effect::mask(shape, Effect::BLOCK_GAIN);
        if (left[shape] + right[shape] < before[shape])
            result |= Effect::mask(shape, Effect::BLOCK_LOSS);
    }
    if ((result & Effect::mask(B4)) && continuation(bits, length, pos))
        result |= Effect::VCF;
    return result;
}

}  // namespace

void write_patterns(std::ostream& output, Rule rule) {
    Table table(ROW_COUNT);
    for (int length = 0; length <= BOARD_SIDE; ++length)
    {
        const unsigned limit = 1u << length;
        if (length >= 5)
        {
            for (unsigned i = limit; i > 0; --i)
                classify(table, length, i - 1, rule);
        }
        for (unsigned bits = 0; bits < limit; ++bits)
        {
            PatternRow row{};
            row.codes = pack(table[pattern_index(bits, length)]);
            for (int pos = 0; pos < length; ++pos)
                row.effects[pos] = effects(table, bits, length, pos);
            output.write(reinterpret_cast<const char*>(&row), sizeof(row));
        }
    }
}

}  // namespace PentaZen
