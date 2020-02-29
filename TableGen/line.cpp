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

    for (auto &i : str)
        if (i == '1')
            ++ret;

    return ret;
}

// Generate all types of materials info of one length
template<Rule r> void generate(int len)
{
    Line line;

    for (auto i = C6; i != MATERIAL_NB; ++i)
        for (auto j = 0; j != (1 << len); ++j)
        {
            line.init(j, len);
            line.MatTable[line.index()][i] = line.check<r>(i);
        }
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
    int res = 0; 
    auto sz = lstr.size();

    for (size_t i = 0; i != sz; ++i)
        res += (lstr[i] - '0') << (sz - 1 - i);

    return res + (1 << sz) - 1;
}

// Return the available '1's for material matching
int Line::piece_avail() const
{
    int ret = pop_cnt(lstr);

    for (auto i =  C5; i != MATERIAL_NB; ++i)
    {
        if (i == F3)
            ret -= ceil(MatTable[index()][i] / 2.0) * piece_req_of(i);
        else
            ret -= MatTable[index()][i] * piece_req_of(i);
    }

    return ret;
}

int Line::check_C6() const
{
    return num_of(lstr, "111111");
}

template<> int Line::check_C5<FREESTYLE>() const
{
    return num_of(lstr, "11111");
}

template<> int Line::check_F4<FREESTYLE>() const
{
    return num_of(lstr, "011110");
}

template<> int Line::check_C5<RENJU>() const
{
    return lstr.size() <= 5 ? num_of(lstr, "11111")
                            : num_of(lstr.substr(0, 6), "111110")
                            + num_of(lstr, "0111110") 
                            + num_of(lstr.substr(lstr.size() - 6, 6), "011111");
}

template<> int Line::check_F4<RENJU>() const
{
    return lstr.size() <= 6 ? num_of(lstr, "011110")
                            : num_of(lstr.substr(0, 7), "0111100")
                            + num_of(lstr, "00111100") 
                            + num_of(lstr.substr(lstr.size() - 7, 7), "0011110");
}

// Return true if material m increases when adding one piece at pos.
// Return false if pos is not empty.
bool Line::check_promotion(Material m, int pos)
{
    if (!is_empty(pos))
        return false;

    int tmp;
    bool ret = false;

    tmp = lookup(m);
    fill(pos);

    if (lookup(m) > tmp)
    {
        ret = true;
        for (Material i = C5; !prior_to(demote(m), i); ++i)
        {
            if (i == m || i == demote(m))
                continue;

            take(pos);
            tmp = lookup(i);
            fill(pos);

            if (lookup(i) < tmp)
            {
                ret = false;
                break;
            }
        }
    }

    take(pos);
    return ret;
}

// Return true if material m decreases when adding one piece at pos.
// Return false if pos is not empty.
bool Line::check_defend(Material m, int pos)
{
    if (!is_empty(pos))
        return false;

    Line left, right;

    left.init(lstr.substr(0, pos));
    right.init(lstr.substr(pos + 1, lstr.size() - 1 - pos));

    // Restrict F3d. Must defend all F3.
    if (m == F3 && lookup(m) > 0)
        return left.lookup(m) + right.lookup(m) == 0 ? true : false;
    else
        return left.lookup(m) + right.lookup(m) < lookup(m) ? true : false;
}

// Return the number of material m
template<Rule r> int Line::check(Material m)
{
    int tmp = 0, ret = 0;

    if (m == C6 && r == RENJU)
        tmp = check_C6();

    else if (m == C5)
        tmp = check_C5<r>();

    else if (m == F4)
        tmp = check_F4<r>();

    else
        for (unsigned int i = 0; i != lstr.size(); ++i)
        {
            // This judgement is essential here but the reason is forgotten...
            if (piece_avail() < piece_req_of(m))
                break;

            if (check_promotion(promote(m), i))
                ++tmp;
        }

    // Adjust to meaningful number
    switch(m)
    {
        case C6:
        case C5:
            tmp = static_cast<bool>(tmp);
            break;
        case B4:
        case B3:
        case B2:
        case B1:
            tmp = tmp < 5 - piece_req_of(m) ? 0 : ceil(tmp / (5.0 - piece_req_of(m)));
            break;
        case F2:
            tmp = tmp < 2 ? 0 : ceil(tmp / 4.0);
            break;
        case F1:
            tmp = tmp < 3 ? 0 : ceil(tmp / 6.0);
            break;
        default:
            break;
    }

    // Restrict according to piece requirement
    if (m == F3)
        ret = tmp;
    else
        while (piece_avail() - piece_req_of(m) * ret > 0 && ret < tmp)
            ++ret;

    return ret;
}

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
