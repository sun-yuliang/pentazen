#pragma once

#include <iostream>
#include <string>

static constexpr int MAX_LEN = 20;
static constexpr int MAX_SIZE = 1 << MAX_LEN;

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

static inline Material operator+(const Material m, const int i)
{
    return static_cast<Material>(static_cast<int>(m) + i);
}

static inline Material operator-(const Material m, const int i)
{
    return static_cast<Material>(static_cast<int>(m) - i);
}

static inline Material &operator++(Material &m)
{
    return m = static_cast<Material>(static_cast<int>(m) + 1);
}

static inline Material promote(const Material m)
{
    return m > C5 ? m - 2 : m;
}

static inline Material demote(const Material m)
{
    return m < F1 && m != C6 ? m + 2 : m;
}

class Line {
    friend std::ostream &operator<<(std::ostream &os, Line &l);

public:
    Line() = default;
    void init(const uint32_t ind, const int len);
    int check(const Material m) const;

private:
    std::string lstr;
    int check_C5() const;
    int check_C6() const;
    int check_F4() const;
};

std::ostream &operator<<(std::ostream &os, Line &l);

void generate(const int len);

void print_table(const int len);
