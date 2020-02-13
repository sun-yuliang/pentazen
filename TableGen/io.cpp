#include <iostream>

#include "io.h"
#include "line.h"

void print_table(const int len)
{
    Line line;

    for (auto i = 0; i < (1 << len); ++i)
    {
        line.init(i, len);
        std::cout << line << " ";
        for (auto j = 0; j < MATERIAL_NB; ++j)
            std::cout << Line::MatTable[line.index()][j] << " ";
        std::cout << std::endl;
    }
}
