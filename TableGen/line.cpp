#include "line.h"

void Line::init(const uint32_t ind)
{
    lstr.clear();
    lstr.append("b");
    for (int i = BOARD_SIZE_LEN - 1; i >= 0; --i)
        ind & (1 << i) ? lstr.append("1") : lstr.append("0");
    lstr.append("b");
}

int Line::num_of(const std::string pat) const
{
    std::string::size_type pos = 0;
    int cnt = 0;
    while ((pos = lstr.find(pat, pos)) != std::string::npos)
    {
        ++pos;
        ++cnt;
    }
    return cnt;
}

int Line::num_of_c5() const
{
    return num_of("b111110") + num_of("0111110") + num_of("011111b");
}

int Line::num_of(const Pattern p) const
{
    switch(p)
    {
        case C5:
            return num_of_c5();
        default:
            return 0;
    }
}
