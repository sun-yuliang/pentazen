#include "line.h"

#include <algorithm>
#include <cassert>
#include <memory.h>

int Line::Table1[MAX_SIZE][Material_NB];
int Line::Table2[MAX_SIZE][MAX_LEN];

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

    // Return true if m1 is prior to m2
    bool prior_to(const Material &m1, const Material &m2)
    {
        if (m2 - m1 >= 2)
            return true;
        else if (m2 - m1 <= 0)
            return false;
        else if (C5 <= m1 && m1 <= F1)
            return m1 & 1 ? false : true;
        else
            return false;
    }

    // Generate one type of material info of one length
    void generate(const Material m, const int len)
    {
        Line line;
        for (auto i = 0; i < (1 << len); ++i)
        {
            line.init(i, len);
            line.Table1[line.index()][m] = line.check(m);
        }
    }

    // Generate all types of materials info of one length
    void generate(const int len)
    {
#ifdef FREESTYLE
        for (auto i = C5; i < Material_NB; ++i)
            generate(i, len);
#else
        for (auto i = C6; i < Material_NB; ++i)
            generate(i, len);
#endif
    }
}

std::ostream &operator<<(std::ostream &os, const Line &l)
{
    os << l.lstr;
    return os;
}

void Line::init(const uint32_t ind, const int len)
{
    assert(5 <= len && len < 32);

    lstr.clear();
    for (auto i = len - 1; i >= 0; --i)
        ind & (1 << i) ? lstr.append("1") : lstr.append("0");
}

int Line::index() const
{
    int res = 0;
    for (unsigned int i = 0; i < lstr.size(); ++i)
        res += (lstr[i] - '0') << (lstr.size() - 1 - i);
    return res + (1 << lstr.size());
}

int Line::check_C6() const
{
    return num_of(lstr, "111111");
}

int Line::check_C5() const
{
#ifdef FREESTYLE
    return num_of(lstr, "11111");
#else
    return lstr.size() <= 5 ? num_of(lstr, "11111")
                            : num_of(lstr.substr(0, 6), "111110")
                            + num_of(lstr, "0111110") 
                            + num_of(lstr.substr(lstr.size() - 6, 6), "011111");
#endif
}

int Line::check_F4() const
{
#ifdef FREESTYLE
    return num_of(lstr, "011110");    
#else
    return lstr.size() <= 6 ? num_of(lstr, "011110")
                            : num_of(lstr.substr(0, 7), "0111100")
                            + num_of(lstr, "00111100") 
                            + num_of(lstr.substr(lstr.size() - 7, 7), "0011110");
#endif
}

// Return true if material m increases when adding one piece at pos.
// Return false if pos is non-empty.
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
            for (Material i = C5; prior_to(i, demote(m)); ++i)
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
int Line::check(const Material m)
{
    int ret = 0;

    if (m == C6)
        ret = check_C6();

    else if (m == C5)
        ret = check_C5();

    else if (m == F4)
        ret = check_F4();

    else
        for (unsigned int i = 0; i < lstr.size(); ++i)
            if (check_promotion(promote(m), i))
                ++ret;

    ret = m == C6 || m == C5 || m == F4 || m == F3 ? static_cast<bool>(ret)
        : m == B3 || m == F2 ? ret / 2
        : m == B2 || m == F1 ? ret / 3
        : m == B1 ? ret / 4 : ret;
    
    return std::min(ret, 3);
}

// Generate the all tables
void generate()
{
    memset(Line::Table1, 0, sizeof(Line::Table1));
    memset(Line::Table2, 0, sizeof(Line::Table2));

    for (auto i = MIN_LEN; i <= MAX_LEN; ++i)
        generate(i);
}

void print_table(const int len)
{
    Line line;

    for (auto i = 0; i < (1 << len); ++i)
    {
        line.init(i, len);
        std::cout << line << " ";
        for (auto j = 0; j < Material_NB; ++j)
            std::cout << Line::Table1[line.index()][j] << " ";
        std::cout << std::endl;
    }
}
