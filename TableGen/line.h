#pragma once

#include <iostream>
#include <string>

constexpr int MIN_LEN = 5;
constexpr int MAX_LEN = 15;
constexpr int MAX_SIZE = 1 << (MAX_LEN + 1);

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
    Material_NB = 10
};

constexpr Material operator+(const Material m, const int i)
{
    return static_cast<Material>(static_cast<int>(m) + i);
}

constexpr Material operator-(const Material m, const int i)
{
    return static_cast<Material>(static_cast<int>(m) - i);
}

inline Material &operator++(Material &m)
{
    return m = static_cast<Material>(static_cast<int>(m) + 1);
}

constexpr Material promote(const Material m)
{
    return m > C5 ? m - 2 : m;
}

constexpr Material demote(const Material m)
{
    return (m < F1 && m != C6) ? m + 2 : m;
}

class Line {
    friend std::ostream &operator<<(std::ostream &os, const Line &l);

public:
    // 2-dimentional array to save material info
    static int Table[MAX_SIZE][Material_NB];

    Line() = default;
    bool is_empty(const int pos) const;
    void fill(const int pos);
    void take(const int pos);
    int lookup(const Material m) const;
    void init(const uint32_t ind, const int len);
    int index() const;
    int check(const Material m);

private:
    std::string lstr;
    int check_C6() const;
    int check_C5() const;
    int check_F4() const;
    bool check_promotion(const Material m, const int pos);
};

std::ostream &operator<<(std::ostream &os, const Line &l);

inline bool Line::is_empty(const int pos) const
{
    return lstr[pos] == '0';
}

inline void Line::fill(const int pos)
{
    lstr[pos] = '1';
}

inline void Line::take(const int pos)
{
    lstr[pos] = '0';
}

inline int Line::lookup(const Material m) const
{
    return Table[index()][m];
}

void generate();

void print_table(const int len);
