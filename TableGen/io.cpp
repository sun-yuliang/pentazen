#include "io.h"
#include "line.h"

namespace {

// Return merged position info
uint16_t merged_position_info(Line &line, const int pos)
{
    uint16_t ret = 0;

    if (pos >= line.size())
        return ret;

    ret |= line.check_promotion(C6, pos) ? 1 << C6a : 0;
    ret |= line.check_promotion(F4, pos) ? 1 << F4a : 0;
    ret |= line.check_promotion(B4, pos) ? 1 << B4a : 0;
    ret |= line.check_promotion(F3, pos) ? 1 << F3a : 0;
    ret |= line.check_promotion(B3, pos) ? 1 << B3a : 0;
    ret |= line.check_promotion(F2, pos) ? 1 << F2a : 0;
    ret |= line.check_promotion(B2, pos) ? 1 << B2a : 0;
    ret |= line.check_promotion(F1, pos) ? 1 << F1a : 0;
    ret |= line.check_promotion(B1, pos) ? 1 << B1a : 0;
    ret |= line.check_defend(B4, pos) ? 1 << B4d : 0;
    ret |= line.check_defend(F3, pos) ? 1 << F3d : 0;
    ret |= line.check_defend(B3, pos) ? 1 << B3d : 0;
    ret |= line.check_defend(F2, pos) ? 1 << F2d : 0;
    ret |= line.check_defend(B2, pos) ? 1 << B2d : 0;
    ret |= line.check_defend(F1, pos) ? 1 << F1d : 0;
    ret |= line.check_defend(B1, pos) ? 1 << B1d : 0;

    return ret;
}

// Output one line in MainTable
void output_table(Line &line)
{
    for (auto i = 0; i != MATERIAL_NB; ++i)
        std::cout << Line::MatTable[line.index()][i] << ", ";

    for (auto i = 0; i != MAX_LEN; ++i)
    {
        std::cout << merged_position_info(line, i);
        if (i == MAX_LEN - 1)
            std::cout << " ";
        else
            std::cout << ", ";
    }
}

} // namespace

// Output MainTable in header file format
void output_table()
{
    Line line;

    std::cout << "#include <stdint.h>" << std::endl << std::endl;
    std::cout << "static uint16_t MainTable[" << MAX_SIZE << "][" << MATERIAL_NB + MAX_LEN << "] = {" << std::endl;

    for (auto i = 0; i <= MAX_LEN; ++i)
        for (auto j = 0; j != (1 << i); ++j)
        {
            std::cout << "    { ";

            line.init(j, i);
            output_table(line);

            if (i == MAX_LEN && j == (1 << i) - 1)
                std::cout << "}" << std::endl;
            else
                std::cout << "}," << std::endl;
        }
    
    std::cout << "};" << std::endl;
}

void print_debug(const int len)
{
    Line line;

    for (auto i = 0; i != (1 << len); ++i)
    {
        line.init(i, len);
        std::cout << line << " ";

        for (auto j = 0; j != MATERIAL_NB; ++j)
            std::cout << Line::MatTable[line.index()][j] << " ";

        std::cout << std::endl;
    }
}
