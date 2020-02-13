#include "line.h"

#include <algorithm>
#include <memory.h>
#include <cmath>

int Line::MatTable[MAX_SIZE][MATERIAL_NB];

namespace {

// Return the occurrence times of s in str
int num_of(const std::string &str, const std::string &s)
{
    std::string::size_type pos = 0;
    int cnt = 0;
    while ((pos = str.find(s, pos)) != std::string::npos)
    {
        ++pos;
        ++cnt;
    }
    return cnt;
}

// Return number of '1' in str
int pop_cnt(const std::string &str)
{
    int ret = 0;
    for (auto i : str)
        if (i == '1')
            ++ret;
    return ret;
}

// Generate one type of material info of one length
template<Rule r> void generate(const Material m, const int len)
{
    Line line;
    for (auto i = 0; i < (1 << len); ++i)
    {
        line.init(i, len);
        line.MatTable[line.index()][m] = line.check<r>(m);
    }
}

// Generate all types of materials info of one length
template<Rule r> void generate(const int len)
{
    for (auto i = C6; i < MATERIAL_NB; ++i)
        generate<r>(i, len);
}

} // namespace

std::ostream &operator<<(std::ostream &os, const Line &l)
{
    os << l.lstr;
    return os;
}

// Initialize the line with index and length
void Line::init(const uint32_t ind, const int len)
{
    lstr.clear();
    for (auto i = len - 1; i >= 0; --i)
        ind & (1u << i) ? lstr.append("1") : lstr.append("0");
}

// Return lookup table index
int Line::index() const
{
    int res = 0; 
    auto sz = lstr.size();
    for (unsigned int i = 0; i < sz; ++i)
        res += (lstr[i] - '0') << (sz - 1 - i);
    return res + (1 << sz);
}

// Return the available '1's for material matching
int Line::piece_avail() const
{
    int ret = pop_cnt(lstr);
    for (auto i =  C5; i < MATERIAL_NB; ++i)
        ret -= MatTable[index()][i] * piece_req_of(i);
    return ret;
}

bool Line::check_C6() const
{
    return num_of(lstr, "111111");
}

template<> bool Line::check_C5<FREESTYLE>() const
{
    return num_of(lstr, "11111");
}

template<> bool Line::check_F4<FREESTYLE>() const
{
    return num_of(lstr, "011110");
}

template<> bool Line::check_C5<RENJU>() const
{
    return lstr.size() <= 5 ? num_of(lstr, "11111")
                            : num_of(lstr.substr(0, 6), "111110")
                            + num_of(lstr, "0111110") 
                            + num_of(lstr.substr(lstr.size() - 6, 6), "011111");
}

template<> bool Line::check_F4<RENJU>() const
{
    return lstr.size() <= 6 ? num_of(lstr, "011110")
                            : num_of(lstr.substr(0, 7), "0111100")
                            + num_of(lstr, "00111100") 
                            + num_of(lstr.substr(lstr.size() - 7, 7), "0011110");
}

// Return true if material m increases when adding one piece at pos.
// Return false if pos is non-empty.
template<Rule r>
bool Line::check_promotion(const Material m, const int pos)
{
    int tmp;
    bool ret = false;

    if (is_empty(pos))
    {
        tmp = lookup(m);
        fill(pos);

        if (lookup(m) - tmp > 0)
        {
            ret = true;
            for (Material i = C5; !prior_to(demote(m), i); ++i)
            {
                if (i == m)
                    continue;

                take(pos);
                tmp = lookup(i);
                fill(pos);

                if (lookup(i) - tmp < 0)
                {
                    ret = false;
                    break;
                }
            }
        }
        take(pos);
    }

    return ret;
}

// Return the number of material m
template<Rule r> int Line::check(const Material m)
{
    int ret = 0;

    if (m == C6 && r == RENJU)
        ret = check_C6();

    else if (m == C5)
        ret = check_C5<r>();

    else if (m == F4)
        ret = check_F4<r>();

    else
        for (unsigned int i = 0; i < lstr.size(); ++i)
        {
            if (piece_avail() < piece_req_of(m))
                break;
            if (check_promotion<r>(promote(m), i))
                ++ret;
        }

    switch(m)
    {
        case C6:
        case C5:
        case F4:
        case F3:
            ret = static_cast<bool>(ret);
            break;
        case B4:
        case B3:
        case B2:
        case B1:
            ret = ret < 5 - piece_req_of(m) ? 0 : ceil(ret / (5.0 - piece_req_of(m)));
            break;
        case F2:
            ret = ret < 2 ? 0
                : ret <= 4 ? 1
                : ret <= 8 ? 2 : 3;
            break;
        case F1:
            ret = ret < 3 ? 0
                : ret <= 6 ? 1
                : ret <= 12 ? 2 : 3;
            break;
        default:
            break;
    }
    
    return std::min(ret, 3);
}

// Generate all tables
void generate(const Rule r)
{
    memset(Line::MatTable, 0, sizeof(Line::MatTable));

    if (r == FREESTYLE)
        for (auto i = MIN_LEN; i <= MAX_LEN; ++i)
            generate<FREESTYLE>(i);

    else if (r == RENJU)
        for (auto i = MIN_LEN; i <= MAX_LEN; ++i)
            generate<RENJU>(i);
}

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
