/*      _____                __    ______
 *     / ___ \              / /   /___  /
 *    / /__/ /___  ____  __/ /_______/ /    ____  ____
 *   / _____/ __ \/ __ \/_   _/ __  / /    / __ \/ __ \
 *  / /    /  ___/ / / / / /_/ /_/ / /____/  ___/ / / /
 * /_/     \____/_/ /_/ /___/\__,_/______/\____/_/ /_/
 *
 * PentaZen pattern generator, by Sun Yuliang.
 */

#pragma once

#include <cassert>
#include <iostream>

// Enum for different game rules.
enum Rule {
  FREESTYLE,
  STANDARD,
  RULE_NUM = 2,
};

// Enum for colors in the game.
enum Color {
  EMPTY = 0,  // Order matters
  BLACK = 1,
  WHITE = 2,
  COLOR_NB = 3,
};

// Enum for different materials in the game.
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
  V4,
  MATERIAL_NB = 11,
  MATERIAL_NONE = 15,  // set 0xff
};

constexpr int P3[15] = {1, 3, 9, 27, 81, 243, 729, 2187, 6561, 19683, 59049, 177147, 531441, 1594323, 4782969};
constexpr int P3_OFFSET[16] =
  {0, 1, 4, 13, 40, 121, 364, 1093, 3280, 9841, 29524, 88573, 265720, 797161, 2391484, 7174453};

constexpr Rule TARGET_RULE = STANDARD;
constexpr int MIN_LINE_LEN = 5;
constexpr int MAX_LINE_LEN = 15;
constexpr int MAT_TABLE_SIZE = 1 << (MAX_LINE_LEN + 1);
constexpr int MAT_TABLE_DC_SIZE = 21523360;  // sum(P3_OFFSET)
constexpr int MAT_TABLE_DC_ENTRY_SIZE = MATERIAL_NB;
constexpr int MAT_TABLE_DC_ENTRY_SIZE_HEADER = 4;

constexpr Color operator+(Color c, int i) {
  return static_cast<Color>(static_cast<int>(c) + i);
}

constexpr Color operator-(Color c, int i) {
  return static_cast<Color>(static_cast<int>(c) - i);
}

inline Color& operator++(Color& c) {
  return c = c + 1;
}

inline Color& operator--(Color& c) {
  return c = c - 1;
}

constexpr Material operator+(Material m, int i) {
  return static_cast<Material>(static_cast<int>(m) + i);
}

constexpr Material operator-(Material m, int i) {
  return static_cast<Material>(static_cast<int>(m) - i);
}

inline Material& operator++(Material& m) {
  return m = m + 1;
}

inline Material& operator--(Material& m) {
  return m = m - 1;
}

inline std::ostream& operator<<(std::ostream& os, const Color c) {
  switch(c) {
    case BLACK:
      os << "X";
      break;
    case WHITE:
      os << "O";
      break;
    case EMPTY:
      os << ".";
      break;
    default:
      os << "E";
  }
  return os;
}

inline std::ostream& operator<<(std::ostream& os, const Material m) {
  switch(m) {
    case C6:
      os << "C6";
      break;
    case C5:
      os << "C5";
      break;
    case F4:
      os << "F4";
      break;
    case B4:
      os << "B4";
      break;
    case F3:
      os << "F3";
      break;
    case B3:
      os << "B3";
      break;
    case F2:
      os << "F2";
      break;
    case B2:
      os << "B2";
      break;
    case F1:
      os << "F1";
      break;
    case B1:
      os << "B1";
      break;
    case V4:
      os << "V4";
      break;
    default:
      os << "ER";
  }
  return os;
}

// Function to return the promoted material.
// For example, B4 to C5, F3 to F4, B1 to B2, etc.
constexpr Material promote(Material m) {
  assert(C6 <= m && m <= B1);
  return m >= B4 ? m - 2 : m;
}

// Function to return the demoted material.
// For example, C5 to B4, F4 to F3, B2 to B1, etc.
constexpr Material demote(Material m) {
  assert(C6 <= m && m <= B1);
  return (C5 <= m && m <= B2) ? m + 2 : m;
}

// Function to return the number of pieces required to form a certain material.
// For example, C6 requires 6 pieces, C5 requires 5 pieces, F4 requires 4 pieces, etc.
constexpr int piece_req_of(Material m) {
  assert(C6 <= m && m <= B1);
  return (m == C6) ? 6 : 5 - m / 2;
}

// Function to check if material m1 is prior to material m2.
// Returns true if m1 is prior, false otherwise.
inline bool prior_to(Material m1, Material m2) {
  assert(C6 <= m1 && m1 <= B1);
  assert(C6 <= m2 && m2 <= B1);
  return (m2 - m1 >= 2) ? true : (m2 - m1 <= 0) ? false : (m1 & 1) ? false : true;
}

// Function to return the array index of a color.
// Subtracts 1 from the Color enum value to get the index.
constexpr int index_of(Color c) {
  return c - 1;
}
