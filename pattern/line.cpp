/*      _____                __    ______
 *     / ___ \              / /   /___  /
 *    / /__/ /___  ____  __/ /_______/ /    ____  ____
 *   / _____/ __ \/ __ \/_   _/ __  / /    / __ \/ __ \
 *  / /    /  ___/ / / / / /_/ /_/ / /____/  ___/ / / /
 * /_/     \____/_/ /_/ /___/\__,_/______/\____/_/ /_/
 *
 * PentaZen pattern generator, by Sun Yuliang.
 */

#include "line.h"

#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstring>
#include <iostream>

namespace {

  // Return the occurrence times of s in str
  int num_of(const std::string& str, const std::string& s) {
    std::string::size_type pos = 0;
    int cnt = 0;

    while((pos = str.find(s, pos)) != std::string::npos) {
      ++pos;
      ++cnt;
    }
    return cnt;
  }

  // Return the number of '1' in str
  int pop_cnt(const std::string& str) {
    int ret = 0;

    for(auto& i: str) {
      if(i == '1')
        ++ret;
    }
    return ret;
  }

}  // namespace

// Set the line with index and length
void Line::set(uint32_t ind, int len) {
  lstr.clear();

  for(auto i = len - 1; i >= 0; --i)
    ind & (1u << i) ? lstr.append("1") : lstr.append("0");
}

// Return the material table index
int Line::index() const {
  int ret = 0, sz = size();

  for(auto i = 0; i != sz; ++i) {
    ret <<= 1;
    ret += lstr[i] - '0';
  }
  return ret + (1 << sz) - 1;
}

// Return index of the leftmost '1'
int Line::start() const {
  int sz = size();

  for(auto i = 0; i != sz; ++i) {
    if(lstr[i] == '1')
      return i;
  }
  return size();
}

// Return index of the rightmost '1'
int Line::end() const {
  int sz = size();

  for(auto i = sz - 1; i >= 0; --i) {
    if(lstr[i] == '1')
      return i;
  }
  return -1;
}

// Return the available pieces for material judgement. This can be too strict.
int Line::piece_avail(Rule r) const {
  int ret = pop_cnt(lstr);

  for(auto m = C6; m <= B1; ++m)
    ret -= lookup(m, r) * piece_req_of(m);

  return std::max(ret, 0);
}

bool Line::judge_C6(Rule r) const {
  if(r == FREESTYLE)
    return 0;
  else
    return num_of(lstr, "111111");
}

bool Line::judge_C5(Rule r) const {
  if(r == FREESTYLE)
    return num_of(lstr, "11111");
  else
    return size() < 6 ? num_of(lstr, "11111")
                      : num_of(lstr.substr(0, 6), "111110") + num_of(lstr, "0111110") +
                          num_of(lstr.substr(size() - 6, 6), "011111");
}

int Line::judge_F4(Rule r) const {
  if(r == FREESTYLE)
    return num_of(lstr, "011110");
  else
    return size() < 7 ? num_of(lstr, "011110")
                      : num_of(lstr.substr(0, 7), "0111100") + num_of(lstr, "00111100") +
                          num_of(lstr.substr(size() - 7, 7), "0011110");
}

int Line::judge_F3(Rule r) const {
  if(r == FREESTYLE) {
    std::string::size_type tmp, pos = 0;
    int ret = 0;

    while(static_cast<int>(pos) < size()) {
      tmp = std::min(
        {lstr.find("001110", pos), lstr.find("010110", pos), lstr.find("011010", pos), lstr.find("011100", pos)});

      if(tmp == std::string::npos)
        break;

      pos = tmp + 4;
      ++ret;
    }
    return ret;
  } else {
    if(size() <= 5)
      return 0;  // this is necessary

    if(size() == 6)
      if(lstr == "001110" || lstr == "010110" || lstr == "011010" || lstr == "011100")
        return 1;

    std::string::size_type tmp, pos = 0;
    int ret = 0;

    std::string str = "0" + lstr + "0";

    while(static_cast<int>(pos) < size()) {
      tmp = std::min(
        {str.find("00011100", pos), str.find("00101100", pos), str.find("00110100", pos), str.find("00111000", pos)});

      if(tmp == std::string::npos)
        break;

      pos = tmp + 4;
      ++ret;
    }
    return ret;
  }
}

int Line::judge_V4(Rule r) const {
  int ret;

  if(r == FREESTYLE) {
    ret = num_of(lstr, "1011100") + num_of(lstr, "0011101");
    return std::min(ret, lookup(B4, r));
  } else {
    ret = size() < 8
            ? num_of(lstr, "1011100") + num_of(lstr, "0011101")
            : num_of(lstr.substr(0, 8), "10111000") + num_of(lstr.substr(0, 8), "00111010") +
                num_of(lstr.substr(size() - 8, 8), "01011100") + num_of(lstr.substr(size() - 8, 8), "00011101") +
                num_of(lstr, "010111000") + num_of(lstr, "000111010");
    return std::min(ret, lookup(B4, r));
  }
}

// Return true if material m increases if adding a piece, i.e. changing '0' to '1',
// at pos. Return false if no increase or pos is not empty, i.e. '0'.
bool Line::judge_promotion(Material m, int pos, Rule r) const {
  if(!is_empty(pos))
    return false;

  Line tmp(lstr);
  bool ret = false;
  tmp.fill(pos);

  if(tmp.lookup(m, r) > lookup(m, r)) {
    ret = true;

    // Check fake promotion. True promotion does not decrease the number of
    // materials of higher or same priority to demote(m).
    for(Material i = C6; !prior_to(demote(m), i); ++i) {
      if(i == m || i == demote(m))
        continue;

      if(tmp.lookup(i, r) < lookup(i, r)) {
        ret = false;
        break;
      }
    }
  }

  return ret;
}

// Return the number of material m in the line
int Line::judge(Material m, Rule r) const {
  int ret = 0, pa = piece_avail(r);

  // Return if there are not enough pieces for material m
  if(pa < piece_req_of(m))
    return ret;

  if(m == C6)
    ret = judge_C6(r);

  else if(m == C5)
    ret = judge_C5(r);

  else if(m == F4)
    ret = judge_F4(r);

  else if(m == F3)
    ret = judge_F3(r);

  else if(m == V4)
    return judge_V4(r);

  else {
    // Boundary for different material
    int b = m == B4 ? 1 : m == B3 ? 2 : m == F2 ? 2 : m == B2 ? 3 : m == F1 ? 3 : 4;

    // Judge by counting promotion positions
    for(auto i = std::max(start() - b, 0); i <= std::min(end() + b, size() - 1); ++i)
      if(judge_promotion(promote(m), i, r))
        ++ret;
  }

  // Transform ret to actual material number
  switch(m) {
    case B4:
    case B3:
    case B2:
    case B1:
      ret = ret < 5 - piece_req_of(m) ? 0 : ceil(ret / (5.0 - piece_req_of(m)));
      break;
    case F2:
      ret = ret < 2 ? 0 : ceil(ret / 4.0);
      break;
    case F1:
      ret = ret < 3 ? 0 : ceil(ret / 6.0);
      break;
    default:
      break;
  }

  // Restrict the return value according to avaliable pieces
  return std::min((int)(ceil((double)pa / piece_req_of(m))), ret);
}

namespace {

  void update_interval_material(const Color* colors, Color color, int begin, int len, int matTableDCIndex, Rule r) {
    int matTableIndex = get_mat_table_index(colors, begin, len);

    if(r == STANDARD && color == BLACK)
      for(auto m = 0; m < MATERIAL_NB; ++m)
        MatTable_S_DC[matTableDCIndex][index_of(color)][m] += MatTable_S[matTableIndex][m];
    else if(r == STANDARD && color == WHITE)
      for(auto m = 0; m < MATERIAL_NB; ++m)
        MatTable_S_DC[matTableDCIndex][index_of(color)][m] += MatTable_F[matTableIndex][m];
    else
      for(auto m = 0; m < MATERIAL_NB; ++m)
        MatTable_F_DC[matTableDCIndex][index_of(color)][m] += MatTable_F[matTableIndex][m];
  }

  void update_line_material(const Color* colors, int len, Rule r) {
    if(len < 5)
      return;

    int index = 0;
    int beginB = -1;
    int beginW = -1;
    int lenB = 0;
    int lenW = 0;
    int matTableDCIndex = get_mat_table_dc_index(colors, 0, len);

    while(len-- > 0) {
      if(colors[index] == EMPTY) {
        beginB = beginB == -1 ? index : beginB;
        beginW = beginW == -1 ? index : beginW;
        ++lenB;
        ++lenW;
      } else if(colors[index] == BLACK) {
        beginB = beginB == -1 ? index : beginB;
        ++lenB;
        if(lenW >= 5)
          update_interval_material(colors, WHITE, beginW, lenW, matTableDCIndex, r);
        beginW = -1;
        lenW = 0;
      } else if(colors[index] == WHITE) {
        beginW = beginW == -1 ? index : beginW;
        ++lenW;
        if(lenB >= 5) {
          update_interval_material(colors, BLACK, beginB, lenB, matTableDCIndex, r);
        }
        beginB = -1;
        lenB = 0;
      }
      ++index;
    }

    if(lenB >= 5)
      update_interval_material(colors, BLACK, beginB, lenB, matTableDCIndex, r);

    if(lenW >= 5)
      update_interval_material(colors, WHITE, beginW, lenW, matTableDCIndex, r);
  }

  // Generate part of mat tables, of the same line length
  void generate_mat_table_helper(int len, Rule r) {
    Line line;
    int lineMax = 1 << len;

    if(r == FREESTYLE) {
      // Generate materials
      for(auto m = C6; m <= B1; ++m) {
        for(auto i = 0; i < lineMax; ++i) {
          line.set(i, len);
          MatTable_F[line.index()][m] = line.judge(m, r);
        }
      }

      // Generate V4. Substract #B4 by #V4
      for(auto i = 0; i < lineMax; ++i) {
        line.set(i, len);
        int index = line.index();
        int cnt = line.judge(V4, r);
        MatTable_F[index][V4] = cnt;
        MatTable_F[index][B4] -= cnt;
      }
    } else {
      // Generate materials
      for(auto m = C6; m <= B1; ++m) {
        for(auto i = 0; i < lineMax; ++i) {
          line.set(i, len);
          MatTable_S[line.index()][m] = line.judge(m, r);
        }
      }

      // Generate V4. Substract #B4 by #V4
      for(auto i = 0; i < lineMax; ++i) {
        line.set(i, len);
        int index = line.index();
        int cnt = line.judge(V4, r);
        MatTable_S[index][V4] = cnt;
        MatTable_S[index][B4] -= cnt;
      }
    }
  }

  Color colorArr[MAX_LINE_LEN];

  // Generate part of mat dc tables, of the same line length
  void generate_mat_table_dc_helper(int len, int lenRemain, Rule r) {
    if(lenRemain <= 0) {
      update_line_material(colorArr, len, r);
      return;
    }

    for(auto c = EMPTY; c != COLOR_NB; ++c) {
      colorArr[lenRemain - 1] = c;
      generate_mat_table_dc_helper(len, lenRemain - 1, r);
    }
  }

}  // namespace

int get_mat_table_index(const Color* colors, int begin, int len) {
  int ret = 0, lenRemain = len;
  while(lenRemain-- > 0) {
    ret *= 2;
    ret += (colors[begin] != EMPTY);
    ++begin;
  }
  return ret + (1 << len) - 1;
}

int get_mat_table_dc_index(const Color* colors, int begin, int len) {
  int ret = 0, lenRemain = len;
  while(lenRemain-- > 0) {
    ret *= COLOR_NB;
    ret += colors[begin];
    ++begin;
  }
  return ret + P3_OFFSET[len];
}

// Generate the whole mat tables
void generate_mat_table() {
  memset(MatTable_F, 0, sizeof(MatTable_F));
  memset(MatTable_S, 0, sizeof(MatTable_S));

  for(auto i = MIN_LINE_LEN; i <= MAX_LINE_LEN; ++i) {
    generate_mat_table_helper(i, FREESTYLE);
    generate_mat_table_helper(i, STANDARD);
  }
}

// Generate the whole mat dc tables
void generate_mat_table_dc() {
  memset(MatTable_F_DC, 0, sizeof(MatTable_F_DC));
  memset(MatTable_S_DC, 0, sizeof(MatTable_S_DC));

  for(auto i = MIN_LINE_LEN; i <= MAX_LINE_LEN; ++i) {
    generate_mat_table_dc_helper(i, i, FREESTYLE);
    generate_mat_table_dc_helper(i, i, STANDARD);
  }
}

// Return merged material info of the line
uint32_t merged_material_info(const Line& line, Rule r) {
  int ret = 0, cnt = 0, tmp;

  // Skip lower level materials if C6, C5 or F4 exist
  for(auto m = C6; m <= F4; ++m) {
    if(lookup(line, m, r) > 0) {
      ret |= m << (cnt++ * 4);
      goto skip;
    }
  }

  // Merge the remaining materials
  for(auto m = B4; m <= B1; ++m) {
    tmp = lookup(line, m, r);
    while(tmp--)
      ret |= m << (cnt++ * 4);
  }

  // V4
  tmp = lookup(line, V4, r);
  while(tmp--)
    ret |= V4 << (cnt++ * 4);

skip:
  // This message should not be printed.
  if(cnt > 8)
    std::cerr << "material capacity is too small\n" << line << " 0x" << std::hex << ret << std::endl;

  // Fill with material none
  while(cnt < 8)
    ret |= MATERIAL_NONE << (cnt++ * 4);

  return ret;
}

// Return merged position information for pos in line
uint32_t merged_position_info(const Line& line, const int pos, Rule r) {
  if(line.size() < 5)
    return 0;

  if(!line.is_empty(pos))
    return 0;

  Line tmp = line;
  Line left(line.lstr.substr(0, pos));
  Line right(line.lstr.substr(pos + 1, line.size() - 1 - pos));
  uint32_t ret = 0;

  tmp.fill(pos);

  // Promotion caused by filling my piece
  if(lookup(tmp, C6, r) > lookup(line, C6, r))
    ret |= 1u << 0;
  if(lookup(tmp, C5, r) > lookup(line, C5, r))
    ret |= 1u << 1;
  if(lookup(tmp, F4, r) > lookup(line, F4, r))
    ret |= 1u << 2;
  if(lookup(tmp, B4, r) > lookup(line, B4, r))
    ret |= 1u << 3;
  if(lookup(tmp, F3, r) > lookup(line, F3, r))
    ret |= 1u << 4;
  if(lookup(tmp, B3, r) > lookup(line, B3, r))
    ret |= 1u << 5;
  if(lookup(tmp, F2, r) > lookup(line, F2, r))
    ret |= 1u << 6;
  if(lookup(tmp, B2, r) > lookup(line, B2, r))
    ret |= 1u << 7;
  if(lookup(tmp, F1, r) > lookup(line, F1, r))
    ret |= 1u << 8;
  if(lookup(tmp, B1, r) > lookup(line, B1, r))
    ret |= 1u << 9;

  // Demotion caused by filling my piece
  if(lookup(tmp, B4, r) < lookup(line, B4, r))
    ret |= 1u << 10;
  if(lookup(tmp, F3, r) < lookup(line, F3, r))
    ret |= 1u << 11;
  if(lookup(tmp, B3, r) < lookup(line, B3, r))
    ret |= 1u << 12;
  if(lookup(tmp, F2, r) < lookup(line, F2, r))
    ret |= 1u << 13;
  if(lookup(tmp, B2, r) < lookup(line, B2, r))
    ret |= 1u << 14;
  if(lookup(tmp, F1, r) < lookup(line, F1, r))
    ret |= 1u << 15;
  if(lookup(tmp, B1, r) < lookup(line, B1, r))
    ret |= 1u << 16;

  // Promotion caused by filling opposite piece
  if(lookup(left, B4, r) + lookup(right, B4, r) > lookup(line, B4, r))
    ret |= 1u << 17;
  if(lookup(left, F3, r) + lookup(right, F3, r) > lookup(line, F3, r))
    ret |= 1u << 18;
  if(lookup(left, B3, r) + lookup(right, B3, r) > lookup(line, B3, r))
    ret |= 1u << 19;
  if(lookup(left, F2, r) + lookup(right, F2, r) > lookup(line, F2, r))
    ret |= 1u << 20;
  if(lookup(left, B2, r) + lookup(right, B2, r) > lookup(line, B2, r))
    ret |= 1u << 21;
  if(lookup(left, F1, r) + lookup(right, F1, r) > lookup(line, F1, r))
    ret |= 1u << 22;
  if(lookup(left, B1, r) + lookup(right, B1, r) > lookup(line, B1, r))
    ret |= 1u << 23;

  // Demotion caused by filling opposite piece
  if(lookup(left, B4, r) + lookup(right, B4, r) < lookup(line, B4, r))
    ret |= 1u << 24;
  if(lookup(left, F3, r) + lookup(right, F3, r) < lookup(line, F3, r))
    ret |= 1u << 25;
  if(lookup(left, B3, r) + lookup(right, B3, r) < lookup(line, B3, r))
    ret |= 1u << 26;
  if(lookup(left, F2, r) + lookup(right, F2, r) < lookup(line, F2, r))
    ret |= 1u << 27;
  if(lookup(left, B2, r) + lookup(right, B2, r) < lookup(line, B2, r))
    ret |= 1u << 28;
  if(lookup(left, F1, r) + lookup(right, F1, r) < lookup(line, F1, r))
    ret |= 1u << 29;
  if(lookup(left, B1, r) + lookup(right, B1, r) < lookup(line, B1, r))
    ret |= 1u << 30;

  // XXX_X X_XXX for VCF
  if(ret & 8 && line.size() >= 7)
    if(
      (2 <= pos && pos <= line.size() - 4 && line.lstr.substr(pos - 2, 6) == "000110") ||
      (3 <= pos && pos <= line.size() - 3 && line.lstr.substr(pos - 3, 6) == "001010") ||
      (4 <= pos && pos <= line.size() - 2 && line.lstr.substr(pos - 4, 6) == "001100") ||
      (1 <= pos && pos <= line.size() - 5 && line.lstr.substr(pos - 1, 6) == "001100") ||
      (2 <= pos && pos <= line.size() - 4 && line.lstr.substr(pos - 2, 6) == "010100") ||
      (3 <= pos && pos <= line.size() - 3 && line.lstr.substr(pos - 3, 6) == "011000"))
      ret |= 1u << 31;

  return ret;
}

// Return color pattern string parsed from material dc table index
std::string parse_index_dc(int index) {
  std::string ret;
  int len = 0;

  while(len <= MAX_LINE_LEN && index > P3_OFFSET[len])
    ++len;

  index -= P3_OFFSET[--len];

  for(auto i = 0; i < len; ++i) {
    switch(index % 3) {
      case 0:
        ret += ".";
        break;
      case 1:
        ret += "X";
        break;
      case 2:
        ret += "O";
        break;
    }
    index /= 3;
  }

  return ret;
}

// Return merged double color material info of index.
// Material enum number for black. Material enum number + 64 for white. -1 for end.
std::string merged_material_info_dc(int index, Rule r) {
  std::string ret = "";
  int cnt = 0, tmp;

  if(r == FREESTYLE) {
    for(auto c = BLACK; c <= WHITE; ++c) {
      // Skip lower level materials if C6, C5 or F4 exist
      for(auto m = C6; m <= F4; ++m) {
        if(MatTable_F_DC[index][index_of(c)][m] > 0) {
          ret += (cnt++ > 0 ? "," : "") + std::to_string(int(m) + index_of(c) * 64);
          continue;
        }
      }

      // Merge the remaining materials
      for(auto m = B4; m <= V4; ++m) {
        tmp = MatTable_F_DC[index][index_of(c)][m];
        while(tmp--)
          ret += (cnt++ > 0 ? "," : "") + std::to_string(int(m) + index_of(c) * 64);
      }
    }
  } else {
    for(auto c = BLACK; c <= WHITE; ++c) {
      // Skip lower level materials if C6, C5 or F4 exist
      for(auto m = C6; m <= F4; ++m) {
        if(MatTable_S_DC[index][index_of(c)][m] > 0) {
          ret += (cnt++ > 0 ? "," : "") + std::to_string(int(m) + index_of(c) * 64);
          continue;
        }
      }

      // Merge the remaining materials
      for(auto m = B4; m <= V4; ++m) {
        tmp = MatTable_S_DC[index][index_of(c)][m];
        while(tmp--)
          ret += (cnt++ > 0 ? "," : "") + std::to_string(int(m) + index_of(c) * 64);
      }
    }
  }

  // This message should not be printed.
  if(cnt > MAT_TABLE_DC_ENTRY_SIZE_HEADER)
    std::cerr << "material capacity is too small.\n" << parse_index_dc(index) << " " << ret << std::endl;

  // Fill with material none
  while(cnt < MAT_TABLE_DC_ENTRY_SIZE_HEADER)
    ret += (cnt++ > 0 ? "," : "") + std::to_string(-1);

  return ret;
}
