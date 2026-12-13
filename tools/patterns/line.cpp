#include "generate.h"

#include <algorithm>
#include <bit>
#include <ostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace PentaZen {
namespace {

using Counts = std::array<uint8_t, MATERIAL_NUM>;
using Table  = std::vector<Counts>;

constexpr int stones(Material m) {
    return m == C6 ? 6 : 5 - m / 2;
}
constexpr int ceil_div(int n, int d) {
    return (n + d - 1) / d;
}

// An open three must have a route to an open four. Count a broken three
// only once when two of its six-cell windows overlap.
int threes(std::string_view line, bool exact) {
    constexpr std::string_view shapes[]{"001110", "010110", "011010", "011100"};
    int                        count = 0;
    for (size_t i = 0; i + 6 <= line.size();)
    {
        const auto window = line.substr(i, 6);
        const bool clear =
            !exact
            || ((i == 0 || line[i - 1] == '0') && (i + 6 == line.size() || line[i + 6] == '0'));
        if (clear && std::ranges::find(shapes, window) != std::end(shapes))
        {
            ++count;
            i += 4;
        }
        else
            ++i;
    }
    return count;
}

int fours(std::string_view line, bool exact) {
    int count = 0;
    for (size_t i = 0; i + 6 <= line.size(); ++i)
        if (line.substr(i, 6) == "011110"
            && (!exact
                || ((i == 0 || line[i - 1] == '0')
                    && (i + 6 == line.size() || line[i + 6] == '0'))))
            ++count;
    return count;
}

// Promotion to a stronger shape must not sacrifice another threat of equal
// or higher priority. The 2021 classifier treats B4 and F3 as peers.
bool promotes(const Counts& before, const Counts& after, Material m) {
    const Material target = m - 2;
    if (after[target] <= before[target])
        return false;
    const int last = m + (m % 2);
    for (int i = 0; i <= last && i < MATERIAL_NUM; ++i)
        if (i != m && i != target && after[i] < before[i])
            return false;
    return true;
}

int weaker_shape(const Table& table, int length, unsigned bits, Material m) {
    const auto& row    = table[pattern_index(bits, length)];
    const int   radius = (m - 1) / 2;
    const int   start  = std::max(0, std::countr_zero(bits) - radius);
    const int   end    = std::min(length, int(std::bit_width(bits)) + radius);
    int         count  = 0;
    for (int i = start; i < end; ++i)
    {
        unsigned filled = bits | (1u << i);
        if (bits != filled && promotes(row, table[pattern_index(filled, length)], m))
            ++count;
    }
    if (m == F2)
        return count < 2 ? 0 : ceil_div(count, 4);
    if (m == F1)
        return count < 3 ? 0 : ceil_div(count, 6);
    const int needed = 5 - stones(m);
    return count < needed ? 0 : ceil_div(count, needed);
}

// Adding a stone always increases the mask. Descending order therefore
// resolves all promotion dependencies without recursion or a global table.
void classify(Table& table, int length, unsigned bits, Rule rule) {
    auto&       row   = table[pattern_index(bits, length)];
    const bool  exact = rule == STANDARD;
    std::string line(length, '0');
    for (int i = 0; i < length; ++i)
        if (bits & (1u << i))
            line[i] = '1';

    int available = std::popcount(bits);
    for (auto m = C6; m != MATERIAL_NUM; ++m)
    {
        if (available < stones(m))
            continue;
        int count = 0;
        switch (m)
        {
            case C6:
                count = exact && line.find("111111") != std::string::npos;
                break;
            case C5:
                for (int i = 0; i + 5 <= length; ++i)
                    if (line.compare(i, 5, "11111") == 0
                        && (!exact
                            || ((i == 0 || line[i - 1] == '0')
                                && (i + 5 == length || line[i + 5] == '0'))))
                    {
                        count = 1;
                        break;
                    }
                break;
            case F4:
                count = fours(line, exact);
                break;
            case F3:
                count = threes(line, exact);
                break;
            default:
                count = weaker_shape(table, length, bits, m);
        }
        row[m] = static_cast<uint8_t>(std::min(count, ceil_div(available, stones(m))));
        available -= row[m] * stones(m);
    }
}

uint32_t pack(const Counts& row) {
    uint32_t result = 0;
    int      shift  = 0;
    for (auto m = C6; m != MATERIAL_NUM; ++m)
    {
        for (int i = 0; i < row[m]; ++i)
        {
            if (shift == 32)
                throw std::logic_error("pattern exceeds eight material codes");
            result |= uint32_t(m) << shift;
            shift += 4;
            if (m <= F4)
                return result | 0xfffffff0u;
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
        unsigned  window = (bits >> start) & 63u;
        const int offset = pos - start;
        if ((window == 0b011000 && offset == 2) || (window == 0b010100 && offset == 3)
            || (window == 0b001010 && offset == 2)
            || (window == 0b001100 && (offset == 1 || offset == 4))
            || (window == 0b000110 && offset == 3))
            return true;
    }
    return false;
}

uint32_t effects(const Table& table, unsigned bits, int length, int pos) {
    if (length < 5 || (bits & (1u << pos)))
        return 0;
    const auto& before = table[pattern_index(bits, length)];
    const auto& after  = table[pattern_index(bits | (1u << pos), length)];
    const auto& left   = table[pattern_index(bits & ((1u << pos) - 1), pos)];
    const auto& right  = table[pattern_index(bits >> (pos + 1), length - pos - 1)];
    uint32_t    result = 0;
    for (auto m = C6; m != MATERIAL_NUM; ++m)
    {
        if (after[m] > before[m])
            result |= 1u << m;
        if (m < B4)
            continue;
        if (after[m] < before[m])
            result |= 1u << (m + Effect::OWN_LOSS);
        if (left[m] + right[m] > before[m])
            result |= 1u << (m + Effect::BLOCK_GAIN);
        if (left[m] + right[m] < before[m])
            result |= 1u << (m + Effect::BLOCK_LOSS);
    }
    if ((result & (1u << B4)) && continuation(bits, length, pos))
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
            for (unsigned i = limit; i > 0; --i)
                classify(table, length, i - 1, rule);
        for (unsigned bits = 0; bits < limit; ++bits)
        {
            PatternRow row{};
            row[0] = pack(table[pattern_index(bits, length)]);
            for (int pos = 0; pos < length; ++pos)
                row[pos + 1] = effects(table, bits, length, pos);
            output.write(reinterpret_cast<const char*>(row.data()), sizeof(row));
        }
    }
}

}  // namespace PentaZen
