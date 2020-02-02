#pragma once

#include <iostream>
#include <string>
#include <vector>

static constexpr int MAX_LEN = 20;
static constexpr int MAX_SIZE = 1 << 20;

enum Material{
    C5,
    Material_NB = 1
};

class Line {
    friend std::ostream &operator<<(std::ostream &os, Line &l);

public:
    Line() = default;
    void init(const std::string s) { lstr = s; }
    void init(const uint32_t ind, const int len);
    int check(const Material m) const;

private:
    std::string lstr;
    int num_of(const std::string s) const;
    int check_c5() const;
};

std::ostream &operator<<(std::ostream &os, Line &l);

void generate(const int size);

void print_table(const int len);
