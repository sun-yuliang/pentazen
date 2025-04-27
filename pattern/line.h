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

#include <string>

#include "type.h"

extern int MatTable_F[MAT_TABLE_SIZE][MATERIAL_NUM];
extern int MatTable_S[MAT_TABLE_SIZE][MATERIAL_NUM];

// Line class contains line info and functions to judge materials
class Line {
  friend std::ostream& operator<<(std::ostream& os, const Line& l);

 public:
  std::string lstr;

  Line() = default;
  Line(const std::string& str);

  void set(const std::string& str);
  void set(uint32_t ind, int len);

  int size() const;
  bool is_empty(int pos) const;
  void fill(int pos);
  void take(int pos);
  int index() const;
  int judge(Material m, Rule r) const;
  bool judge_promotion(Material m, int pos, Rule r) const;

 private:
  int start() const;
  int end() const;
  int lookup(Material m, Rule r) const;
  int piece_avail(Rule r) const;
  bool judge_C6(Rule r) const;
  bool judge_C5(Rule r) const;
  int judge_F4(Rule r) const;
  int judge_F3(Rule r) const;
};

std::ostream& operator<<(std::ostream& os, const Line& l);

inline Line::Line(const std::string& str) {
  lstr = str;
}

inline void Line::set(const std::string& str) {
  lstr = str;
}

inline int Line::size() const {
  return lstr.size();
}

inline bool Line::is_empty(int pos) const {
  return lstr[pos] == '0';
}

inline void Line::fill(int pos) {
  lstr[pos] = '1';
}

inline void Line::take(int pos) {
  lstr[pos] = '0';
}

inline int Line::lookup(Material m, Rule r) const {
  return r == FREESTYLE ? MatTable_F[index()][m] : MatTable_S[index()][m];
}

inline int lookup(const Line& line, Material m, Rule r) {
  return r == FREESTYLE ? MatTable_F[line.index()][m] : MatTable_S[line.index()][m];
}

inline std::ostream& operator<<(std::ostream& os, const Line& l) {
  os << l.lstr;
  return os;
}

void generate_mat_tables();

uint32_t merged_material_info(const Line& line, Rule r);

uint32_t merged_position_info(const Line& line, const int pos, Rule r);
