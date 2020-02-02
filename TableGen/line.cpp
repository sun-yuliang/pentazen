#include "line.h"

#include <cmath>

namespace {

    // Array to save material stats
    int MatArray[MAX_SIZE][Material_NB];
}

std::ostream &operator<<(std::ostream &os, Line &l)
{
    os << l.lstr;
    return os;
}

// len should be smaller than 32 to avoid overflow
void Line::init(const uint32_t ind, const int len)
{
    lstr.clear();
    lstr.append("b");
    for (auto i = len - 1; i >= 0; --i)
        ind & (1 << i) ? lstr.append("1") : lstr.append("0");
    lstr.append("b");
}

int Line::num_of(const std::string s) const
{
    std::string::size_type pos = 0;
    int cnt = 0;
    while ((pos = lstr.find(s, pos)) != std::string::npos)
    {
        ++pos;
        ++cnt;
    }
    return cnt;
}

int Line::check_c5() const
{
    return num_of("b111110") || num_of("0111110") || num_of("011111b");
}

int Line::check(const Material m) const
{
    switch (m)
    {
        case C5:
            return check_c5();
        default:
            return 0;
    }
}

static void generate(const Material m, const int len)
{
    Line line;
    for (auto i = 0; i < (1 << len); ++i)
    {
        line.init(i, len);
        MatArray[i][m] = line.check(m);
    }
}

void generate(const int len)
{
    generate(C5, len);
}

void print_table(const int len)
{
    Line line;
    for (auto i = 0; i < (1 << len); ++i)
    {
        line.init(i, len);
        std::cout << line << " ";
        for (auto j = 0; j < Material_NB; ++j)
            std::cout << MatArray[i][j] << " ";
        std::cout << std::endl;
    }
}
