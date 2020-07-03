/*      _____                __    ______
 *     / ___ \              / /   /___  /
 *    / /__/ /___  ____  __/ /_______/ /    ____  ____
 *   / _____/ __ \/ __ \/_   _/ __  / /    / __ \/ __ \
 *  / /    /  ___/ / / / / /_/ /_/ / /____/  ___/ / / /
 * /_/     \____/_/ /_/ /___/\__,_/______/\____/_/ /_/
 *
 * PentaZen helper program, by Sun Yuliang.
 */

#include "line.h"

#include <iostream>

// Global material table
int MatTable[MAT_TABLE_SIZE][MATERIAL_NB];

namespace {

// Output the whole table in c header file format
void output_to_c_header()
{
    Line line;

    std::cout << "#include <stdint.h>" << std::endl << std::endl;
    std::cout << "static uint32_t MainTable[" << MAT_TABLE_SIZE << "][" << MAX_LINE_LEN + 1 << "] = {"; 

    for (auto i = 0; i <= MAX_LINE_LEN; ++i)
        for (auto j = 0; j != (1 << i); ++j)
        {
            line.set(j, i);
            std::cout << (i != 0 ? ",\n" : "\n") << "    { " << merged_material_info(line);

            for (auto i = line.size() - 1; i >= 0; --i)
                std::cout << ", " << merged_position_info(line, i);

            std::cout << " }";
        }
    
    std::cout << "\n};" << std::endl;
}

// For debug
void output_debug(const int len)
{
    Line line;

    for (auto i = 0; i != (1 << len); ++i)
    {
        line.set(i, len);
        std::cout << line << " ";

        for (auto m = 0; m != MATERIAL_NB; ++m)
            std::cout << MatTable[line.index()][m] << " ";

        std::cout << std::endl;
    }
}

} // namespace

int main()
{
#if 1
    generate(FREESTYLE);
    output_to_c_header();
#endif

#if 0
    generate(STANDARD);
    output_debug(15);
#endif

    return 0;
}
