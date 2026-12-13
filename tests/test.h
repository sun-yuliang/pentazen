#pragma once

#include "game/board.h"

#include <source_location>
#include <stdexcept>
#include <string>

namespace PentaZen::Tests {
inline void check(bool                 condition,
                  const char*          description,
                  std::source_location where = std::source_location::current()) {
    if (!condition)
        throw std::runtime_error(std::string(where.file_name()) + "(" + std::to_string(where.line())
                                 + ") " + description);
}

#define CHECK(...) check(static_cast<bool>(__VA_ARGS__), #__VA_ARGS__)

inline void play(Board& board, std::initializer_list<Move> moves) {
    for (Move m : moves)
    {
        CHECK(is_ok(m) && board.is_empty(m));
        board.do_move(m);
    }
}

void coordinates();
void undo();
void openings();
void freestyle();
void standard();
void renju();
void gomocup();
void move_order();
void cache();
void clock_budget();
void workers();
}  // namespace PentaZen::Tests
