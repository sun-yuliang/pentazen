/*      _____                __    ______
 *     / ___ \              / /   /___  /
 *    / /__/ /___  ____  __/ /_______/ /    ____  ____
 *   / _____/ __ \/ __ \/_   _/ __  / /    / __ \/ __ \
 *  / /    /  ___/ / / / / /_/ /_/ / /____/  ___/ / / /
 * /_/     \____/_/ /_/ /___/\__,_/______/\____/_/ /_/
 *
 * PentaZen, a Gomoku/Renju playing engine developed by Sun Yuliang.
 */

#pragma once

#include <cassert>
#include <cstdint>

namespace PentaZen {

constexpr int BOARD_SIZE = 15;
constexpr int BOARD_SIZE_2D = BOARD_SIZE * BOARD_SIZE;
constexpr int BOARD_CAPACITY_BIT = 5;
constexpr int BOARD_CAPACITY = 1 << BOARD_CAPACITY_BIT;
constexpr int BOARD_CAPACITY_2D = BOARD_CAPACITY * BOARD_CAPACITY;
constexpr int BOARD_BOUNDARY = 4;

// BLACK refers to the first move side, not necessary to be black
enum Piece : uint8_t {
  EMPTY = 0,
  BLACK = 1,
  WHITE = 2,
  PIECE_NB = 3,
  PIECE_OUT = 4,
};

class Move {
 public:
  Move() = default;
  constexpr explicit Move(uint16_t d) : data(d) {}

  constexpr Move(int r, int f) : data(((r + BOARD_BOUNDARY) << BOARD_CAPACITY_BIT) + f + BOARD_BOUNDARY) {}

  constexpr int rank() const { return (data >> BOARD_CAPACITY_BIT) - BOARD_BOUNDARY; }

  constexpr int file() const { return (data & (BOARD_CAPACITY - 1)) - BOARD_BOUNDARY; }

  constexpr bool isLegal() const {
    int r = rank();
    int f = file();
    return 0 <= r && r < BOARD_SIZE && 0 <= r && r < BOARD_SIZE;
  }

  constexpr bool operator==(const Move& m) const { return data == m.data; }
  constexpr bool operator!=(const Move& m) const { return data != m.data; }

  static constexpr Move null() { return Move(BOARD_CAPACITY_2D); }
  static constexpr Move none() { return Move(0); }

  constexpr std::uint16_t raw() const { return data; }

 private:
  uint16_t data;
};

// Toggle piece color
constexpr Piece operator~(Piece p) {
  return Piece(p ^ 3);
}

std::ostream& operator<<(std::ostream& os, const Piece& p) {
  if(p == EMPTY) {
    std::cout << ".";
  } else if(p == BLACK) {
    std::cout << "X";
  } else if(p == WHITE) {
    std::cout << "O";
  } else {
    assert(false);
  }
  return os;
}

std::ostream& operator<<(std::ostream& os, const Move& m) {
  if(m == Move::null()) {
    std::cout << "Null";
  } else if(m == Move::none()) {
    std::cout << "None";
  } else {
    std::cout << char('a' + m.file()) << BOARD_SIZE - m.rank();
  }
  return os;
}

}  // namespace PentaZen
