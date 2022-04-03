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

enum PZRule { PZ_FREESTYLE, PZ_STANDARD, RULE_NUM = 2 };

// Change for different rules and board sizes
constexpr PZRule TARGET_RULE = PZ_STANDARD;
constexpr int MIN_LINE_LEN = 5;
constexpr int MAX_LINE_LEN = 15;
constexpr int MAT_TABLE_SIZE = 1 << (MAX_LINE_LEN + 1);

enum PZMaterial {
  PZ_C6,
  PZ_C5,
  PZ_F4,
  PZ_B4,
  PZ_F3,
  PZ_B3,
  PZ_F2,
  PZ_B2,
  PZ_F1,
  PZ_B1,
  PZ_MATERIAL_NUM = 10,
  PZ_MATERIAL_NONE = 15,  // set 0xff
};

constexpr PZMaterial operator+(PZMaterial m, int i) {
  return PZMaterial(static_cast<int>(m) + i);
}

constexpr PZMaterial operator-(PZMaterial m, int i) {
  return PZMaterial(static_cast<int>(m) - i);
}

inline PZMaterial& operator++(PZMaterial& m) {
  return m = m + 1;
}

// Return the promoted material
// PZ_B4 -> PZ_C5
// PZ_F3 -> PZ_F4
// ...
// PZ_B1 -> PZ_B2
constexpr PZMaterial promote(PZMaterial m) {
  return m >= PZ_B4 ? m - 2 : m;
}

// Return the demoted material
// PZ_C5 -> PZ_B4
// PZ_F4 -> PZ_F3
// ...
// PZ_B2 -> PZ_B1
constexpr PZMaterial demote(PZMaterial m) {
  return PZ_C5 <= m && m <= PZ_B2 ? m + 2 : m;
}

// Return #pieces to form the material
// PZ_C6 -> 6
// PZ_C5 -> 5
// PZ_F4 -> 4
// ...
constexpr int piece_req_of(PZMaterial m) {
  return m == PZ_C6 ? 6 : 5 - m / 2;
}

// Return true if m1 is prior to m2
inline bool prior_to(PZMaterial m1, PZMaterial m2) {
  return m2 - m1 >= 2 ? true : m2 - m1 <= 0 ? false : m1 & 1 ? false : true;
}
