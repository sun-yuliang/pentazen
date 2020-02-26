#pragma once

#include <iostream>
#include <string>

// Line length constants. Change MAX_LEN to generate tables
// for board of different sizes.
constexpr int MIN_LEN = 5;
constexpr int MAX_LEN = 15;
constexpr int MAX_SIZE = 1 << (MAX_LEN + 1);

enum Rule {
    FREESTYLE,
    RENJU,
    RULE_NB = 2
};

enum Material {
    C6,
    C5,
    F4,
    B4,
    F3,
    B3,
    F2,
    B2,
    F1,
    B1,
    MATERIAL_NB = 10,
    MATERIAL_NULL = 11,
    MATERIAL_CAPACITY = 5
};

enum MaterialMask {
    C6a,
    F4a,
    B4a,
    F3a,
    B3a,
    F2a,
    B2a,
    F1a,
    B1a,
    B4d,
    F3d,
    B3d,
    F2d,
    B2d,
    F1d,
    B1d,
    MATERIAL_MASK_NB = 16
};

constexpr Material operator+(Material m, int i)
{
    return Material(static_cast<int>(m) + i);
}

constexpr Material operator-(Material m, int i)
{
    return Material(static_cast<int>(m) - i);
}

inline Material &operator++(Material &m)
{
    return m = m + 1;
}

constexpr Material promote(Material m)
{
    return m >= B4 ? m - 2 : m;
}

constexpr Material demote(Material m)
{
    return C5 <= m && m <= B2 ? m + 2 : m;
}

constexpr int piece_req_of(Material m)
{
    return m == C6 ? 6 : 5 - m / 2;
}

inline bool prior_to(Material m1, Material m2)
{
    return m2 - m1 >= 2 ? true
         : m2 - m1 <= 0 ? false
         : m1 & 1 ? false : true;
}

class Line {
    friend std::ostream &operator<<(std::ostream &os, const Line &l);

public:
    // 2-dimentional arrays to save material info
    static int MatTable[MAX_SIZE][MATERIAL_NB];

    Line() = default;
    void init(const std::string &str);
    void init(uint32_t ind, int len);
    int size() const;
    int index() const;
    template<Rule r> int check(Material m);
    bool check_promotion(Material m, int pos);
    bool check_defend(Material m, int pos);

private:
    std::string lstr;
    bool is_empty(int pos) const;
    void fill(int pos);
    void take(int pos);
    int lookup(Material m) const;
    int piece_avail() const;
    int check_C6() const;
    template<Rule r> int check_C5() const;
    template<Rule r> int check_F4() const;
};

std::ostream &operator<<(std::ostream &os, const Line &l);

inline void Line::init(const std::string &str)
{
    lstr = str;
}

inline int Line::size() const
{
    return lstr.size();
}

inline bool Line::is_empty(int pos) const
{
    return lstr[pos] == '0';
}

inline void Line::fill(int pos)
{
    lstr[pos] = '1';
}

inline void Line::take(int pos)
{
    lstr[pos] = '0';
}

inline int Line::lookup(Material m) const
{
    return MatTable[index()][m];
}

void generate(Rule r);
