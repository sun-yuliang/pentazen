#include "line.h"

#include <cassert>

namespace {

    // Array to save material stats
    int MatArray[MAX_SIZE][Material_NB];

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

    Material operator-(const Material m, const int i)
    {
        return static_cast<Material>(static_cast<int>(m) - i);
    }

    Material &operator++(Material &m)
    {
        return m = static_cast<Material>(static_cast<int>(m) + 1);
    }

    bool prior(const Material &m1, const Material &m2)
    {
        if (m2 - m1 >= 2)
            return true;
        else if (m2 - m1 <= 0)
            return false;
        switch (m1)
        {
            case C6:
                return false;
            case C5:
                return false;
            case F4:
                return true;
            case B4:
                return false;
            case F3:
                return true;
            case B3:
                return false;
            case F2:
                return true;
            case B2:
                return false;
            case F1:
                return true;
            default:
                return false;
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

// Return the number of material m
int Line::check(const Material m) const
{
    if (m == C6)
        return check_C6();
    else if (m == C5)
        return check_C5();
    else if (m == F4)
        return check_F4();
    else
    {
        std::string nstr = lstr;
        int sub, cnt = 0;

        for (unsigned int i = 0; i < nstr.size(); ++i)
        {
            if (is_empty(nstr, i))
            {
                fill(nstr, i);
                if ((sub = lookup(nstr, m - 2) - lookup(lstr, m - 2)) > 0)
                {
                    for (Material j = C5; j < m; ++j)
                        if (prior(j, m) && j != m - 2 && lookup(nstr, j) - lookup(lstr, j) < 0)
                            goto check_fails;
                    ++cnt;
                }
check_fails:
                take(nstr, i);
            }
        }

        return cnt;
    }
}

// Generate all types of materials in MatArray
void generate(const int len)
{
    generate(C6, len);
    generate(C5, len);
    generate(F4, len);
    generate(B4, len);
    generate(F3, len);
    generate(B3, len);
    generate(F2, len);
    generate(B2, len);
    generate(F1, len);
    generate(B1, len);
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
