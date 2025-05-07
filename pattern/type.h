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

enum Rule {
  FREESTYLE,
  STANDARD,
  RULE_NUM = 2,
};

enum Color {
  EMPTY = 0,  // Order matters
  BLACK = 1,
  WHITE = 2,
  COLOR_NB = 3,
};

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

// Change for different rules and board sizes
constexpr Rule TARGET_RULE = STANDARD;
constexpr int MIN_LINE_LEN = 5;
constexpr int MAX_LINE_LEN = 15;
constexpr int MAT_TABLE_SIZE = 1 << (MAX_LINE_LEN + 1);
constexpr int MAT_TABLE_DC_SIZE = 21523360;  // sum(P3_OFFSET)
constexpr int MAT_TABLE_DC_ENTRY_SIZE = MATERIAL_NB;
constexpr int MAT_TABLE_DC_ENTRY_SIZE_HEADER = 4;

constexpr Color operator+(Color c, int i) {
  return Color(static_cast<int>(c) + i);
}

constexpr Color operator-(Color c, int i) {
  return Color(static_cast<int>(c) - i);
}

inline Color& operator++(Color& c) {
  return c = c + 1;
}

inline Color& operator--(Color& c) {
  return c = c - 1;
}

constexpr Material operator+(Material m, int i) {
  return Material(static_cast<int>(m) + i);
}

constexpr Material operator-(Material m, int i) {
  return Material(static_cast<int>(m) - i);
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
      std::cout << "X";
      break;
    case WHITE:
      std::cout << "O";
      break;
    case EMPTY:
      std::cout << ".";
      break;
    default:
      std::cout << "E";
  }
  return os;
}

inline std::ostream& operator<<(std::ostream& os, const Material m) {
  switch(m) {
    case C6:
      std::cout << "C6";
      break;
    case C5:
      std::cout << "C5";
      break;
    case F4:
      std::cout << "F4";
      break;
    case B4:
      std::cout << "B4";
      break;
    case F3:
      std::cout << "F3";
      break;
    case B3:
      std::cout << "B3";
      break;
    case F2:
      std::cout << "F2";
      break;
    case B2:
      std::cout << "B2";
      break;
    case F1:
      std::cout << "F1";
      break;
    case B1:
      std::cout << "B1";
      break;
    case V4:
      std::cout << "V4";
      break;
    default:
      std::cout << "ER";
  }
  return os;
}

// Return the promoted material
// B4 -> C5
// F3 -> F4
// ...
// B1 -> B2
constexpr Material promote(Material m) {
  assert(C6 <= m && m <= B1);
  return m >= B4 ? m - 2 : m;
}

// Return the demoted material
// C5 -> B4
// F4 -> F3
// ...
// B2 -> B1
constexpr Material demote(Material m) {
  assert(C6 <= m && m <= B1);
  return C5 <= m && m <= B2 ? m + 2 : m;
}

// Return #pieces to form the material
// C6 -> 6
// C5 -> 5
// F4 -> 4
// ...
constexpr int piece_req_of(Material m) {
  assert(C6 <= m && m <= B1);
  return m == C6 ? 6 : 5 - m / 2;
}

// Return true if m1 is prior to m2
inline bool prior_to(Material m1, Material m2) {
  assert(C6 <= m1 && m1 <= B1);
  assert(C6 <= m2 && m2 <= B1);
  return m2 - m1 >= 2 ? true : m2 - m1 <= 0 ? false : m1 & 1 ? false : true;
}

// Return the array index of color
constexpr int index_of(Color c) {
  return c - 1;
}
