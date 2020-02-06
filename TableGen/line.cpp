#include "line.h"

#include <cassert>

namespace {

    // 2-dimentional array to save material info
    int MatArray[MAX_SIZE][Material_NB];

    bool is_empty(const std::string &str, const int pos)
    {
        return str[pos] == '0';
    }

    void fill(std::string &str, const int pos)
    {
        str[pos] = '1';
    }

    void take(std::string &str, const int pos)
    {
        str[pos] = '0';
    }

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
    bool prior(const Material &m1, const Material &m2)
    {
        if (m2 - m1 >= 2)
            return true;
        else if (m2 - m1 <= 0)
            return false;
        switch (m1)
        {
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

    // Return the binary int value of lstr
    int get_index(const std::string &str)
    {
        int res = 0;
        for (unsigned int i = 0; i < str.size(); ++i)
            res += (str[i] - '0') << (str.size() - 1 - i);
        return res;
    }

    // Return the number of material m by table lookup
    int lookup(const std::string &str, const Material m)
    {
        return MatArray[get_index(str)][m];
    }

    // Return the increment number of material m when adding one piece at pos in str
    int check_promotion(const std::string &str, const Material m, const int pos)
    {
        std::string nstr = str;
        int ret;

        if (is_empty(nstr, pos))
        {
            fill(nstr, pos);

            if ((ret = lookup(nstr, m) - lookup(str, m)) > 0)
            {
                for (Material j = C5; prior(j, demote(m)); ++j)
                    if (j != m && lookup(nstr, j) - lookup(str, j) < 0)
                    {
                        ret = 0;
                        break;
                    }
            }
            else
                ret = 0;
            
            take(nstr, pos);
        }

        return ret;
    }

    // Generate one type of material info for all line combinations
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
        int ret = 0;

        for (unsigned int i = 0; i < lstr.size(); ++i)
            if (is_empty(lstr, i) && check_promotion(lstr, promote(m), i))
                ++ret;

        return ret;
    }
}

// Generate MatArray
void generate(const int len)
{
    for (auto i = C6; i < Material_NB; ++i)
        generate(i, len);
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
