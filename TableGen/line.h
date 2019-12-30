#pragma once

#include <cstdint>
#include <string>
#include <vector>

constexpr int BOARD_SIZE_LEN = 20;

enum Pattern {
    C6,
    C5,
    O4,
    B4,
    O3,
    B3,
    O2,
    B2,
    O1,
    B1,
    Pattern_NB = 10
};

class Line {
public:
    Line() = default;
    void init(const std::string s) { lstr = s; }
    void init(const uint32_t ind);
    int num_of(const Pattern p) const;

private:
    std::string lstr;
    std::vector<Pattern> pvec;
    int num_of(const std::string pat) const;
    int num_of_c5() const;
};
