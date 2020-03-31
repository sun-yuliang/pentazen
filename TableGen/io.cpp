#include "io.h"
#include "line.h"

#include <algorithm>

namespace {

// Return merged material info for line
uint32_t merged_material_info(const Line &line)
{
    int ret = 0, cnt = 0, tmp;

    // Skip lower level materials if C6, C5 or F4 exist
    for (auto m = C6; m <= F4; ++m)
    {
        if (lookup(line, m) > 0)
        {
            ret |= m << cnt++ * 4;
            goto A;
        }
    }

    // Output other materials
    for (auto m = B4; m <= B1; ++m)
    {
        tmp = lookup(line, m);
        while (tmp--)
            ret |= m << cnt++ * 4;
    }

A:
    // This message should not be printed. If does, the return value is wrong.
    if (cnt > MATERIAL_CAPACITY)
        std::cerr << "material capacity is too small\n" << line << std::endl;

    // Fill with material null
    while (cnt < MATERIAL_CAPACITY)
        ret |= MATERIAL_NONE << cnt++ * 4;
    
    return ret;
}

// Return merged position info for pos in line
uint32_t merged_position_info(const Line &line, const int pos)
{
    if (line.size() < 5)
        return 0;
    
    if (!line.is_empty(pos))
        return 0;

    Line tmp = line;
    Line left(line.lstr.substr(0, pos));
    Line right(line.lstr.substr(pos + 1, line.size() - 1 - pos));
    uint32_t ret = 0;

    tmp.fill(pos);

    // Promotion caused by filling my piece
    if (lookup(tmp, C6) > lookup(line, C6)) ret |= 1u << 0;
    if (lookup(tmp, C5) > lookup(line, C5)) ret |= 1u << 1;
    if (lookup(tmp, F4) > lookup(line, F4)) ret |= 1u << 2;
    if (lookup(tmp, B4) > lookup(line, B4)) ret |= 1u << 3;
    if (lookup(tmp, F3) > lookup(line, F3)) ret |= 1u << 4;
    if (lookup(tmp, B3) > lookup(line, B3)) ret |= 1u << 5;
    if (lookup(tmp, F2) > lookup(line, F2)) ret |= 1u << 6;
    if (lookup(tmp, B2) > lookup(line, B2)) ret |= 1u << 7;
    if (lookup(tmp, F1) > lookup(line, F1)) ret |= 1u << 8;
    if (lookup(tmp, B1) > lookup(line, B1)) ret |= 1u << 9;

    // Demotion caused by filling my piece
    if (lookup(tmp, B4) < lookup(line, B4)) ret |= 1u << 10;
    if (lookup(tmp, F3) < lookup(line, F3)) ret |= 1u << 11;
    if (lookup(tmp, B3) < lookup(line, B3)) ret |= 1u << 12;
    if (lookup(tmp, F2) < lookup(line, F2)) ret |= 1u << 13;
    if (lookup(tmp, B2) < lookup(line, B2)) ret |= 1u << 14;
    if (lookup(tmp, F1) < lookup(line, F1)) ret |= 1u << 15;
    if (lookup(tmp, B1) < lookup(line, B1)) ret |= 1u << 16;

    // Promotion caused by filling opposite piece
    if (lookup(left, B4) + lookup(right, B4) > lookup(line, B4)) ret |= 1u << 17;
    if (lookup(left, F3) + lookup(right, F3) > lookup(line, F3)) ret |= 1u << 18;
    if (lookup(left, B3) + lookup(right, B3) > lookup(line, B3)) ret |= 1u << 19;
    if (lookup(left, F2) + lookup(right, F2) > lookup(line, F2)) ret |= 1u << 20;
    if (lookup(left, B2) + lookup(right, B2) > lookup(line, B2)) ret |= 1u << 21;
    if (lookup(left, F1) + lookup(right, F1) > lookup(line, F1)) ret |= 1u << 22;
    if (lookup(left, B1) + lookup(right, B1) > lookup(line, B1)) ret |= 1u << 23;

    // Demotion caused by filling opposite piece
    if (lookup(left, B4) + lookup(right, B4) < lookup(line, B4)) ret |= 1u << 24;
    if (lookup(left, F3) + lookup(right, F3) < lookup(line, F3)) ret |= 1u << 25;
    if (lookup(left, B3) + lookup(right, B3) < lookup(line, B3)) ret |= 1u << 26;
    if (lookup(left, F2) + lookup(right, F2) < lookup(line, F2)) ret |= 1u << 27;
    if (lookup(left, B2) + lookup(right, B2) < lookup(line, B2)) ret |= 1u << 28;
    if (lookup(left, F1) + lookup(right, F1) < lookup(line, F1)) ret |= 1u << 29;
    if (lookup(left, B1) + lookup(right, B1) < lookup(line, B1)) ret |= 1u << 30;

    // XXX_X  X_XXX
    if (ret & 8 && line.size() >= 7)
    {
        if (   (2 <= pos && pos <= line.size() - 4 && line.lstr.substr(pos - 2, 6) == "000110")
            || (3 <= pos && pos <= line.size() - 3 && line.lstr.substr(pos - 3, 6) == "001010")
            || (4 <= pos && pos <= line.size() - 2 && line.lstr.substr(pos - 4, 6) == "001100")
            || (1 <= pos && pos <= line.size() - 5 && line.lstr.substr(pos - 1, 6) == "001100")
            || (2 <= pos && pos <= line.size() - 4 && line.lstr.substr(pos - 2, 6) == "010100")
            || (3 <= pos && pos <= line.size() - 3 && line.lstr.substr(pos - 3, 6) == "011000"))
            ret |= 1u << 31;
    }

    return ret;
}

} // namespace

// Output the whole MainTable in c header file format
void output_table()
{
    Line line;

    std::cout << "#include <stdint.h>" << std::endl << std::endl;
    std::cout << "static uint32_t MainTable[" << MAX_SIZE << "][" << MAX_LEN + 1 << "] = {"; 

    for (auto i = 0; i <= MAX_LEN; ++i)
        for (auto j = 0; j != (1 << i); ++j)
        {
            line.init(j, i);

            std::cout << (i != 0 ? ",\n" : "\n") << "    { " << merged_material_info(line);

            for (auto i = line.size() - 1; i >= 0; --i)
                std::cout << ", " << merged_position_info(line, i);

            std::cout << " }";
        }
    
    std::cout << "\n};" << std::endl;
}

// For debug
void print_debug(const int len)
{
    Line line;

    for (auto i = 0; i != (1 << len); ++i)
    {
        line.init(i, len);
        std::cout << line << " ";

        for (auto m = 0; m != MATERIAL_NB; ++m)
            std::cout << Line::MatTable[line.index()][m] << " ";

        std::cout << std::endl;
    }
}
