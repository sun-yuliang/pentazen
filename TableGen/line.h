#pragma once

#define FREESTYLE

#include <iostream>
#include <string>

constexpr int MIN_LEN = 5;
constexpr int MAX_LEN = 5;
constexpr int MAX_SIZE = 1 << (MAX_LEN + 1);

// Material types, which can be compressed to a 16-bit unsigned int
enum Material {
    C6,    // 1-bit
    C5,    // 1-bit
    F4,    // 1-bit
    B4,    // 2-bit
    F3,    // 1-bit
    B3,    // 2-bit
    F2,    // 2-bit
    B2,    // 2-bit
    F1,    // 2-bit
    B1,    // 2-bit
    Material_NB = 10
};

enum MaterialMask {
    C6a = 1,
    F4a = 2,
    B4a = 4,
    F3a = 8,
    B3a = 16,
    F2a = 32,
    B4d = 64,
    F3d = 128,
    MaterialMask_INVALID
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
    return C6 < m && m < F1 ? m + 2 : m;
}

class Line {
    friend std::ostream &operator<<(std::ostream &os, const Line &l);

public:
    // 2-dimentional arrays to save material info
    static int Table1[MAX_SIZE][Material_NB];
    static int Table2[MAX_SIZE][MAX_LEN];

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
    return Table1[index()][m];
}

void generate();

void print_table(const int len);
