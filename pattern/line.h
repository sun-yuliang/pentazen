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

#include "type.h"

#include <string>

extern int8_t MatTable_F[MAT_TABLE_SIZE][MATERIAL_NB];
extern int8_t MatTable_S[MAT_TABLE_SIZE][MATERIAL_NB];

extern int8_t MatTable_F_DC[MAT_TABLE_DC_SIZE][2][MAT_TABLE_DC_ENTRY_SIZE];
extern int8_t MatTable_S_DC[MAT_TABLE_DC_SIZE][2][MAT_TABLE_DC_ENTRY_SIZE];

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
  int judge_V4(Rule r) const;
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

int get_mat_table_index(const Color* colors, int begin, int len);
int get_mat_table_dc_index(const Color* colors, int begin, int len);

void generate_mat_table();
void generate_mat_table_dc();

uint32_t merged_material_info(const Line& line, Rule r);
uint32_t merged_position_info(const Line& line, const int pos, Rule r);

std::string parse_index_dc(int index);
std::string merged_material_info_dc(int index, Rule r);
