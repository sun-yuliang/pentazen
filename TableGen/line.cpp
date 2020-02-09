#include "line.h"

#include <cassert>
#include <memory.h>

int Line::Table[MAX_SIZE][Material_NB];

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
            line.Table[line.index()][m] = line.check(m);
        }
    }

    // Generate all types of materials info of one length
    void generate(const int len)
    {
        for (auto i = C6; i < Material_NB; ++i)
            generate(i, len);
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
    return num_of(lstr, "111111") && 1;
}

int Line::check_C5() const
{
    if (lstr.size() <= 5)
        return num_of(lstr, "11111");
    else
    {
        return num_of(lstr.substr(0, 6), "111110") || num_of(lstr, "0111110") 
            || num_of(lstr.substr(lstr.size() - 6, 6), "011111");
    }
}

int Line::check_F4() const
{
    if (lstr.size() <= 6)
        return num_of(lstr, "011110");
    else
    {
        return num_of(lstr.substr(0, 7), "0111100") || num_of(lstr, "00111100") 
            || num_of(lstr.substr(lstr.size() - 7, 7), "0011110");
    }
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
    if (m == C6)
        return check_C6();

    else if (m == C5)
        return check_C5();

    else if (m == F4)
        return check_F4();

    else
    {
        int ret = 0;

        for (unsigned int i = 0; i < lstr.size(); ++i)
            if (check_promotion(promote(m), i))
                ++ret;

        return ret;
    }
}

// Generate the whole table
void generate()
{
    memset(Line::Table, 0, sizeof(Line::Table));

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
            std::cout << Line::Table[line.index()][j] << " ";
        std::cout << std::endl;
    }
}
