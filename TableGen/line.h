#pragma once

#include <iostream>
#include <string>

static constexpr int MAX_LEN = 20;
static constexpr int MAX_SIZE = 1 << MAX_LEN;

enum Material{
    C6,
    C5,
    F4,
    B4,
    Material_NB = 4
};

class Line {
    friend std::ostream &operator<<(std::ostream &os, Line &l);

public:
    Line() = default;
    void init(const uint32_t ind, const int len);
    int check(const Material m) const;

private:
    std::string lstr;
    int num_of_C5(int &pos) const;
    int num_of_C6(int &pos) const;
    int num_of_F4(int &pos) const;
    int num_of_B4() const;
};

std::ostream &operator<<(std::ostream &os, Line &l);

void generate(const int len);

void print_table(const int len);
