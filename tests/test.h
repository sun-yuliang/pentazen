#pragma once

#include <source_location>
#include <stdexcept>
#include <string>
#include <string_view>

namespace PentaZen::Tests {

inline void check(bool                 condition,
                  std::string_view     description,
                  std::source_location where = std::source_location::current()) {
    if (!condition)
        throw std::runtime_error(std::string(where.file_name()) + "(" + std::to_string(where.line())
                                 + ") " + std::string(description));
}

#define PENTAZEN_CHECK(...) ::PentaZen::Tests::check(static_cast<bool>(__VA_ARGS__), #__VA_ARGS__)

void coordinates();
void undo();
void openings();
void freestyle();
void standard();
void renju();
void gomocup();
void move_order();
void forced_moves();
void cache();
void cache_distance();
void clock_budget();
void workers();
void fixed_depth();
void continuous_fours();

}  // namespace PentaZen::Tests
