#include "line.h"

#include <algorithm>
#include <cmath>
#include <memory.h>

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

    for (auto &i : str)
        if (i == '1')
            ++ret;

    return ret;
}

} // namespace

// Initialize the line with index and length
void Line::init(uint32_t ind, int len)
{
    lstr.clear();

    for (auto i = len - 1; i >= 0; --i)
        ind & (1u << i) ? lstr.append("1") : lstr.append("0");
}

// Return lookup table index
int Line::index() const
{
    int ret = 0;

    for (auto i = 0; i != size(); ++i)
    {
        ret <<= 1;
        ret += lstr[i] - '0';
    }
    
    return ret + (1 << size()) - 1;
}

// Return the available pieces for material judgement. If C5 exists
// in line, return 0. The return value maybe inexact in some cases.
int Line::piece_avail() const
{
    int ret = pop_cnt(lstr);

    for (auto i = C6; i != MATERIAL_NB; ++i)
        ret -= MatTable[index()][i] * piece_req_of(i);

    return std::max(ret, 0);
}

bool Line::judge_C6() const
{
    return num_of(lstr, "111111");
}

template<> bool Line::judge_C5<FREESTYLE>() const
{
    return num_of(lstr, "11111");
}

template<> int Line::judge_F4<FREESTYLE>() const
{
    return num_of(lstr, "011110");
}

template<> int Line::judge_F3<FREESTYLE>() const
{
    std::string::size_type tmp, pos = 0;
    int ret = 0;

    while (static_cast<int>(pos) < size())
    {
        tmp = std::min({lstr.find("001110", pos), lstr.find("010110", pos),
                        lstr.find("011010", pos), lstr.find("011100", pos)});

        if (tmp == std::string::npos)
            break;
        
        pos = tmp + 4;
        ++ret;
    }

    return ret;
}

template<> bool Line::judge_C5<RENJU>() const
{
    return size() < 6 ? num_of(lstr, "11111")
                      : num_of(lstr.substr(0, 6), "111110")
                      + num_of(lstr, "0111110")
                      + num_of(lstr.substr(size() - 6, 6), "011111");
}

template<> int Line::judge_F4<RENJU>() const
{
    return size() < 7 ? num_of(lstr, "011110")
                      : num_of(lstr.substr(0, 7), "0111100")
                      + num_of(lstr, "00111100")
                      + num_of(lstr.substr(size() - 7, 7), "0011110");
}

template<> int Line::judge_F3<RENJU>() const
{
    if (size() <= 5) 
        return 0;    // this is necessary

    if (size() == 6)
        if (lstr == "001110" || lstr == "010110" || lstr == "011010" || lstr == "011100")
            return 1;
   
    std::string::size_type tmp, pos = 0;
    int ret = 0;

    std::string str = "0" + lstr + "0";

    while (static_cast<int>(pos) < size())
    {
        tmp = std::min({str.find("00011100", pos), str.find("00101100", pos),
                        str.find("00110100", pos), str.find("00111000", pos)});

        if (tmp == std::string::npos)
            break;
        
        pos = tmp + 4;
        ++ret;
    }

    return ret;
}

// Return true if material m increases when adding one piece at pos.
// Return false if pos is not empty.
bool Line::judge_promotion(Material m, int pos) const
{
    if (!is_empty(pos))
        return false;

    Line tmp(lstr);
    bool ret = false;

    tmp.fill(pos);

    if (tmp.lookup(m) > lookup(m))
    {
        ret = true;

        // Check if fake promotion
        for (Material i = C6; !prior_to(demote(m), i); ++i)
        {
            if (i == m || i == demote(m))
                continue;

            if (tmp.lookup(m) < lookup(m))
            {
                ret = false;
                break;
            }
        }
    }

    return ret;
}

// Return the number of material m
template<Rule r> int Line::judge(Material m) const
{
    int ret = 0, pa = piece_avail();

    // Return if there are not enough pieces for material m
    if (pa < piece_req_of(m))
        return ret;

    if (m == C6 && r == RENJU)
        ret = judge_C6();

    else if (m == C5)
        ret = judge_C5<r>();

    else if (m == F4)
        ret = judge_F4<r>();
    
    else if (m == F3)
        ret = judge_F3<r>();

    else
    {
        // calculate boundary according to material m
        int b = m == B4 ? 1
              : m == B3 ? 2
              : m == F2 ? 2
              : m == B2 ? 3
              : m == F1 ? 3
              : m == B1 ? 4 : 4;

        for (auto i = std::max(start() - b, 0); i <= std::min(end() + b, size() - 1); ++i)
            if (judge_promotion(promote(m), i))
                ++ret;
    }

    // Adjust ret to actual material number
    switch(m)
    {
        case B4:
        case B3:
        case B2:
        case B1:
            ret = ret < 5 - piece_req_of(m) ? 0 : ceil(ret / (5.0 - piece_req_of(m)));
            break;
        case F2:
            ret = ret < 2 ? 0 : ceil(ret / 4.0);
            break;
        case F1:
            ret = ret < 3 ? 0 : ceil(ret / 6.0);
            break;
        default:
            break;
    }

    // Restrict the return value
    return std::min((int)(ceil((double)pa / piece_req_of(m))), ret);
}

namespace {

// Generate part of tables, with the same line length
template<Rule r> void generate(int len)
{
    Line line;

    for (auto m = C6; m != MATERIAL_NB; ++m)
        for (auto i = 0; i != (1 << len); ++i)
        {
            line.init(i, len);
            line.MatTable[line.index()][m] = line.judge<r>(m);
        }
}

} // namespace

// Generate all tables
void generate(Rule r)
{
    memset(Line::MatTable, 0, sizeof(Line::MatTable));

    if (r == FREESTYLE)
        for (auto i = MIN_LEN; i <= MAX_LEN; ++i)
            generate<FREESTYLE>(i);

    else if (r == RENJU)
        for (auto i = MIN_LEN; i <= MAX_LEN; ++i)
            generate<RENJU>(i);
}

std::ostream &operator<<(std::ostream &os, const Line &l)
{
    os << l.lstr;
    return os;
}
