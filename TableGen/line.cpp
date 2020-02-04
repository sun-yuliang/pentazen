#include "line.h"

#include <cassert>

namespace {

    // Array to save material stats
    int MatArray[MAX_SIZE][Material_NB];

    // Return the occurrence times of s in str.
    // Save the starting index of the last occurence in pos.
    int num_of(const std::string &str, const std::string &s, int &pos)
    {
        std::string::size_type tmp = 0;
        int cnt = 0;
        while ((tmp = str.find(s, tmp)) != std::string::npos)
        {
            pos = tmp;
            ++tmp;
            ++cnt;
        }
        return cnt;
    }

    // Return the binary value of lstr
    int GetIndex(const std::string &str)
    {
        int res = 0;
        for (unsigned int i = 0; i < str.size(); ++i)
            res += (str[i] - '0') << (str.size() - 1 - i);
        return res;
    }

    // Return true if pos is empty in str
    bool is_empty(const std::string &str, const int pos)
    {
        return str[pos] == '0';
    }

    // set '1' at pos in str
    void fill(std::string &str, const int pos)
    {
        str[pos] = '1';
    }

    // set '0' at pos in str
    void take(std::string &str, const int pos)
    {
        str[pos] = '0';
    }

    // Return the material number
    int lookup(const std::string &str, const Material m)
    {
        return MatArray[GetIndex(str)][m];
    }

    // Generate one type of material in MatArray
    void generate(const Material m, const int len)
    {
        Line line;
        for (auto i = 0; i < (1 << len); ++i)
        {
            line.init(i, len);
            MatArray[i][m] = line.check(m);
        }
    }
}

std::ostream &operator<<(std::ostream &os, Line &l)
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

// Return 1 if C6 exists in lstr.
// Save in pos the starting index of the last occurence.
int Line::num_of_C6(int &pos) const
{
    return num_of(lstr, "111111", pos) && 1;
}

// Return 1 if C5 exists in lstr.
// Save in pos the starting index of the last occurence.
int Line::num_of_C5(int &pos) const
{
    if (lstr.size() <= 5)
        return num_of(lstr, "11111", pos);
    else
    {
        return num_of(lstr.substr(0, 6), "111110", pos) || num_of(lstr, "0111110", pos) 
            || num_of(lstr.substr(lstr.size() - 6, 6), "011111", pos);
    }
}

// Return 1 if F4 exists in lstr. pos could be meaningless here.
int Line::num_of_F4(int &pos) const
{
    if (lstr.size() <= 6)
        return num_of(lstr, "011110", pos);
    else
    {
        return num_of(lstr.substr(0, 7), "0111100", pos) || num_of(lstr, "00111100", pos) 
            || num_of(lstr.substr(lstr.size() - 7, 7), "0011110", pos);
    }
}

// Return B4 number in lstr
int Line::num_of_B4() const
{
    std::string nstr = lstr;
    int sub, cnt = 0;

    for (unsigned int i = 0; i < nstr.size(); ++i)
    {
        if (is_empty(nstr, i))
        {
            fill(nstr, i);
            if ((sub = lookup(nstr, C5) - lookup(lstr, C5)) > 0)
                if (lookup(nstr, F4) == lookup(lstr, F4))
                     cnt += sub;
            take(nstr, i);
        }
    }
    return cnt;
}

int Line::check(const Material m) const
{
    int pos;
    switch (m)
    {
        case C6:
            return num_of_C6(pos);
        case C5:
            return num_of_C5(pos);
        case F4:
            return num_of_F4(pos);
        case B4:
            return num_of_B4();
        default:
            return 0;
    }
}

// Generate all types of materials in MatArray
void generate(const int len)
{
    generate(C6, len);
    generate(C5, len);
    generate(F4, len);
    generate(B4, len);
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
