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

  // Return the number of occurrences of s in str
  int count_occurrences(const std::string& str, const std::string& s) {
    std::string::size_type pos = 0;
    int count = 0;

    while((pos = str.find(s, pos)) != std::string::npos) {
      ++pos;
      ++count;
    }
    return count;
  }

  // Return the number of '1' in str
  int count_ones(const std::string& str) {
    int count = 0;

    for(char c: str) {
      if(c == '1') {
        ++count;
      }
    }
    return count;
  }
}  // namespace

// Set the line with index and length
void Line::set(uint32_t ind, int len) {
  lstr.clear();

  for(int i = len - 1; i >= 0; --i) {
    lstr += (ind & (1u << i)) ? '1' : '0';
  }
}

// Return the material table index
int Line::index() const {
  int result = 0;
  int sz = size();

  for(int i = 0; i < sz; ++i) {
    result <<= 1;
    result += lstr[i] - '0';
  }
  return result + (1 << sz) - 1;
}

// Return index of the leftmost '1'
int Line::start() const {
  int sz = size();

  for(int i = 0; i < sz; ++i) {
    if(lstr[i] == '1') {
      return i;
    }
  }
  return sz;
}

// Return index of the rightmost '1'
int Line::end() const {
  int sz = size();

  for(int i = sz - 1; i >= 0; --i) {
    if(lstr[i] == '1') {
      return i;
    }
  }
  return -1;
}

// Return the available pieces for material judgement. This can be over strict.
int Line::piece_avail(Rule r) const {
  int available = count_ones(lstr);

  for(Material m = C6; m <= B1; ++m) {
    available -= lookup(m, r) * piece_req_of(m);
  }
  return std::max(available, 0);
}

// Judge C6 material according to the rule
bool Line::judge_C6(Rule r) const {
  return r == FREESTYLE ? false : count_occurrences(lstr, "111111") > 0;
}

// Judge C5 material according to the rule
bool Line::judge_C5(Rule r) const {
  if(r == FREESTYLE) {
    return count_occurrences(lstr, "11111") > 0;
  }
  if(size() < 6) {
    return count_occurrences(lstr, "11111") > 0;
  }
  return count_occurrences(lstr.substr(0, 6), "111110") + count_occurrences(lstr, "0111110") +
           count_occurrences(lstr.substr(size() - 6, 6), "011111") >
         0;
}

// Judge F4 material according to the rule
int Line::judge_F4(Rule r) const {
  if(r == FREESTYLE) {
    return count_occurrences(lstr, "011110");
  }
  if(size() < 7) {
    return count_occurrences(lstr, "011110");
  }
  return count_occurrences(lstr.substr(0, 7), "0111100") + count_occurrences(lstr, "00111100") +
         count_occurrences(lstr.substr(size() - 7, 7), "0011110");
}

// Judge F3 material according to the rule
int Line::judge_F3(Rule r) const {
  if(r == FREESTYLE) {
    int pos = 0;
    int count = 0;

    while(pos < size()) {
      std::string::size_type minPos = std::min(
        {lstr.find("001110", pos), lstr.find("010110", pos), lstr.find("011010", pos), lstr.find("011100", pos)});

      if(minPos == std::string::npos) {
        break;
      }
      pos = minPos + 4;
      ++count;
    }
    return count;
  } else {
    if(size() <= 5) {
      return 0;  // This is necessary
    }

    if(size() == 6) {
      if(lstr == "001110" || lstr == "010110" || lstr == "011010" || lstr == "011100") {
        return 1;
      }
    }

    std::string padded = "0" + lstr + "0";
    int pos = 0;
    int count = 0;

    while(pos < size()) {
      std::string::size_type minPos = std::min(
        {padded.find("00011100", pos),
         padded.find("00101100", pos),
         padded.find("00110100", pos),
         padded.find("00111000", pos)});

      if(minPos == std::string::npos) {
        break;
      }
      pos = minPos + 4;
      ++count;
    }
    return count;
  }
}

// Judge V4 material according to the rule
int Line::judge_V4(Rule r) const {
  int count;

  if(r == FREESTYLE) {
    count = count_occurrences(lstr, "1011100") + count_occurrences(lstr, "0011101");
  } else {
    if(size() < 8) {
      count = count_occurrences(lstr, "1011100") + count_occurrences(lstr, "0011101");
    } else {
      count = count_occurrences(lstr.substr(0, 8), "10111000") + count_occurrences(lstr.substr(0, 8), "00111010") +
              count_occurrences(lstr.substr(size() - 8, 8), "01011100") +
              count_occurrences(lstr.substr(size() - 8, 8), "00011101") + count_occurrences(lstr, "010111000") +
              count_occurrences(lstr, "000111010");
    }
  }
  return std::min(count, lookup(B4, r));
}

// Return true if material m increases when adding a piece at pos.
// Return false if no increase or pos is not empty.
bool Line::judge_promotion(Material m, int pos, Rule r) const {
  if(!is_empty(pos)) {
    return false;
  }

  Line tmp(lstr);
  tmp.fill(pos);

  bool isPromotion = tmp.lookup(m, r) > lookup(m, r);

  if(isPromotion) {
    // Check fake promotion. True promotion does not decrease the number of
    // materials of higher or same priority to demote(m).
    for(Material i = C6; !prior_to(demote(m), i); ++i) {
      if(i == m || i == demote(m)) {
        continue;
      }
      if(tmp.lookup(i, r) < lookup(i, r)) {
        isPromotion = false;
        break;
      }
    }
  }
  return isPromotion;
}

// Return the number of material m in the line
int Line::judge(Material m, Rule r) const {
  int result = 0;
  int available = piece_avail(r);

  // Return if there are not enough pieces for material m
  if(available < piece_req_of(m)) {
    return result;
  }

  if(m == V4) {
    return judge_V4(r);
  }

  if(m == C6) {
    result = judge_C6(r) ? 1 : 0;
  } else if(m == C5) {
    result = judge_C5(r) ? 1 : 0;
  } else if(m == F4) {
    result = judge_F4(r);
  } else if(m == F3) {
    result = judge_F3(r);
  } else {
    // Boundary for different material
    int boundary = (m == B4) ? 1 : (m == B3 || m == F2) ? 2 : (m == B2 || m == F1) ? 3 : 4;

    // Judge by counting promotion positions
    for(int i = std::max(start() - boundary, 0); i <= std::min(end() + boundary, size() - 1); ++i) {
      if(judge_promotion(promote(m), i, r)) {
        ++result;
      }
    }
  }

  // Transform ret to actual material number
  switch(m) {
    case B4:
    case B3:
    case B2:
    case B1:
      result = (result < 5 - piece_req_of(m)) ? 0 : static_cast<int>(std::ceil(result / (5.0 - piece_req_of(m))));
      break;
    case F2:
      result = (result < 2) ? 0 : static_cast<int>(std::ceil(result / 4.0));
      break;
    case F1:
      result = (result < 3) ? 0 : static_cast<int>(std::ceil(result / 6.0));
      break;
    default:
      break;
  }

  // Restrict the return value according to avaliable pieces
  return std::min(static_cast<int>(std::ceil(static_cast<double>(available) / piece_req_of(m))), result);
}

namespace {

  // Update the material values in the double color material table based on the given interval.
  void update_interval_material(const Color* colors, Color color, int begin, int len, int matTableDCIndex, Rule r) {
    int matTableIndex = get_mat_table_index(colors, begin, len);

    int8_t (*sourceTable)[MATERIAL_NB] = (r == STANDARD && color == WHITE)   ? MatTable_F
                                         : (r == STANDARD && color == BLACK) ? MatTable_S
                                                                             : MatTable_F;
    int8_t (*targetTable)[2][MAT_TABLE_DC_ENTRY_SIZE] = (r == STANDARD) ? MatTable_S_DC : MatTable_F_DC;

    for(int m = 0; m < MATERIAL_NB; ++m) {
      targetTable[matTableDCIndex][index_of(color)][m] += sourceTable[matTableIndex][m];
    }
  }

  // Update the line material by processing consecutive intervals of BLACK and WHITE colors.
  void update_line_material(const Color* colors, int len, Rule r) {
    if(len < 5)
      return;

    struct Interval {
      int begin = -1;
      int length = 0;
    };

    Interval black, white;
    int matTableDCIndex = get_mat_table_dc_index(colors, 0, len);

    for(int i = 0; i < len; ++i) {
      Color current = colors[i];

      // Update interval start and length
      if(current == EMPTY) {
        black.begin = (black.begin == -1) ? i : black.begin;
        white.begin = (white.begin == -1) ? i : white.begin;
        ++black.length;
        ++white.length;
      } else if(current == BLACK) {
        black.begin = (black.begin == -1) ? i : black.begin;
        ++black.length;
        if(white.length >= 5) {
          update_interval_material(colors, WHITE, white.begin, white.length, matTableDCIndex, r);
        }
        white = {-1, 0};
      } else if(current == WHITE) {
        white.begin = (white.begin == -1) ? i : white.begin;
        ++white.length;
        if(black.length >= 5) {
          update_interval_material(colors, BLACK, black.begin, black.length, matTableDCIndex, r);
        }
        black = {-1, 0};
      }
    }

    // Process remaining intervals after the loop
    if(black.length >= 5) {
      update_interval_material(colors, BLACK, black.begin, black.length, matTableDCIndex, r);
    }
    if(white.length >= 5) {
      update_interval_material(colors, WHITE, white.begin, white.length, matTableDCIndex, r);
    }
  }

  // Generate part of the material tables for a specific line length and rule.
  void generate_mat_table_helper(int len, Rule r) {
    Line line;
    int lineMax = 1 << len;
    int8_t (*matTable)[MATERIAL_NB] = (r == FREESTYLE) ? MatTable_F : MatTable_S;

    // Generate materials for all possible lines
    for(Material m = C6; m <= B1; ++m) {
      for(int i = 0; i < lineMax; ++i) {
        line.set(i, len);
        matTable[line.index()][m] = line.judge(m, r);
      }
    }

    // Generate V4 and adjust B4 count
    for(int i = 0; i < lineMax; ++i) {
      line.set(i, len);
      int index = line.index();
      int v4Count = line.judge(V4, r);
      matTable[index][V4] = v4Count;
      matTable[index][B4] -= v4Count;
    }
  }

  Color colorArr[MAX_LINE_LEN];

  // Recursively generate part of the double color material tables by exploring all possible color combinations.
  void generate_mat_table_dc_helper(int len, int lenRemain, Rule r) {
    if(lenRemain <= 0) {
      update_line_material(colorArr, len, r);
      return;
    }

    for(Color c = EMPTY; c != COLOR_NB; ++c) {
      colorArr[lenRemain - 1] = c;
      generate_mat_table_dc_helper(len, lenRemain - 1, r);
    }
  }

}  // namespace

int get_mat_table_index(const Color* colors, int begin, int len) {
  int result = 0;
  int lenRemain = len;

  while(lenRemain-- > 0) {
    result *= 2;
    result += (colors[begin] != EMPTY);
    ++begin;
  }
  return result + (1 << len) - 1;
}

int get_mat_table_dc_index(const Color* colors, int begin, int len) {
  int result = 0;
  int lenRemain = len;

  while(lenRemain-- > 0) {
    result *= COLOR_NB;
    result += colors[begin];
    ++begin;
  }
  return result + P3_OFFSET[len];
}

// Generate the whole mat tables
void generate_mat_table() {
  memset(MatTable_F, 0, sizeof(MatTable_F));
  memset(MatTable_S, 0, sizeof(MatTable_S));

  for(int i = MIN_LINE_LEN; i <= MAX_LINE_LEN; ++i) {
    generate_mat_table_helper(i, FREESTYLE);
    generate_mat_table_helper(i, STANDARD);
  }
}

// Generate the whole mat dc tables
void generate_mat_table_dc() {
  memset(MatTable_F_DC, 0, sizeof(MatTable_F_DC));
  memset(MatTable_S_DC, 0, sizeof(MatTable_S_DC));

  for(int i = MIN_LINE_LEN; i <= MAX_LINE_LEN; ++i) {
    generate_mat_table_dc_helper(i, i, FREESTYLE);
    generate_mat_table_dc_helper(i, i, STANDARD);
  }
}

// Return the merged material information of a line for the given rule.
uint32_t merged_material_info(const Line& line, Rule r) {
  int result = 0;
  int count = 0;
  int tmp;

  // Skip lower level materials if C6, C5 or F4 exist
  for(auto m = C6; m <= F4; ++m) {
    if(line.lookup(m, r) > 0) {
      result |= m << (count * 4);
      ++count;
      // Jump to the skip label to avoid further processing of lower level materials
      goto skip;
    }
  }

  // Merge the remaining materials (from B4 to B1)
  for(auto m = B4; m <= B1; ++m) {
    tmp = line.lookup(m, r);
    while(tmp--) {
      result |= m << (count * 4);
      ++count;
    }
  }

  // Process V4
  tmp = line.lookup(V4, r);
  while(tmp--) {
    result |= V4 << (count * 4);
    ++count;
  }

skip:
  // This message should not be printed.
  if(count > 8) {
    std::cerr << "material capacity is too small\n" << line << " 0x" << std::hex << result << std::endl;
  }

  // Fill the remaining positions with MATERIAL_NONE
  while(count < 8) {
    result |= MATERIAL_NONE << (count * 4);
    ++count;
  }

  return result;
}

// Return merged position information for a specific position in the line.
uint32_t merged_position_info(const Line& line, const int pos, Rule r) {
  // Check if the line is too short or the position is not empty
  if(line.size() < 5 || !line.is_empty(pos))
    return 0;

  // Create modified lines for analysis
  Line filledLine = line;
  filledLine.fill(pos);

  Line left(line.lstr.substr(0, pos));
  Line right(line.lstr.substr(pos + 1));

  uint32_t result = 0;

  // Bit positions for promotion and demotion flags
  enum PromotionBits {
    PROMOTE_C6 = 0,
    PROMOTE_C5 = 1,
    PROMOTE_F4 = 2,
    PROMOTE_B4 = 3,
    PROMOTE_F3 = 4,
    PROMOTE_B3 = 5,
    PROMOTE_F2 = 6,
    PROMOTE_B2 = 7,
    PROMOTE_F1 = 8,
    PROMOTE_B1 = 9,
  };

  enum DemotionBits {
    DEMOTE_B4 = 10,
    DEMOTE_F3 = 11,
    DEMOTE_B3 = 12,
    DEMOTE_F2 = 13,
    DEMOTE_B2 = 14,
    DEMOTE_F1 = 15,
    DEMOTE_B1 = 16,
  };

  enum OpponentPromotionBits {
    OPP_PROMOTE_B4 = 17,
    OPP_PROMOTE_F3 = 18,
    OPP_PROMOTE_B3 = 19,
    OPP_PROMOTE_F2 = 20,
    OPP_PROMOTE_B2 = 21,
    OPP_PROMOTE_F1 = 22,
    OPP_PROMOTE_B1 = 23,
  };

  enum OpponentDemotionBits {
    OPP_DEMOTE_B4 = 24,
    OPP_DEMOTE_F3 = 25,
    OPP_DEMOTE_B3 = 26,
    OPP_DEMOTE_F2 = 27,
    OPP_DEMOTE_B2 = 28,
    OPP_DEMOTE_F1 = 29,
    OPP_DEMOTE_B1 = 30,
  };

  // VCF pattern bit
  const uint32_t VCF_PATTERN_BIT = 1u << 31;

  // Helper function to check promotion
  auto checkPromotion = [&](Material m, int bit) {
    if(lookup(filledLine, m, r) > lookup(line, m, r))
      result |= 1u << bit;
  };

  // Helper function to check demotion
  auto checkDemotion = [&](Material m, int bit) {
    if(lookup(filledLine, m, r) < lookup(line, m, r))
      result |= 1u << bit;
  };

  // Helper function to check opponent's promotion/demotion
  auto checkOpponentEffect = [&](Material m, int promoteBit, int demoteBit) {
    int leftCount = lookup(left, m, r);
    int rightCount = lookup(right, m, r);
    int originalCount = lookup(line, m, r);

    if(leftCount + rightCount > originalCount)
      result |= 1u << promoteBit;
    if(leftCount + rightCount < originalCount)
      result |= 1u << demoteBit;
  };

  // Check promotion caused by filling my piece
  checkPromotion(C6, PROMOTE_C6);
  checkPromotion(C5, PROMOTE_C5);
  checkPromotion(F4, PROMOTE_F4);
  checkPromotion(B4, PROMOTE_B4);
  checkPromotion(F3, PROMOTE_F3);
  checkPromotion(B3, PROMOTE_B3);
  checkPromotion(F2, PROMOTE_F2);
  checkPromotion(B2, PROMOTE_B2);
  checkPromotion(F1, PROMOTE_F1);
  checkPromotion(B1, PROMOTE_B1);

  // Check demotion caused by filling my piece
  checkDemotion(B4, DEMOTE_B4);
  checkDemotion(F3, DEMOTE_F3);
  checkDemotion(B3, DEMOTE_B3);
  checkDemotion(F2, DEMOTE_F2);
  checkDemotion(B2, DEMOTE_B2);
  checkDemotion(F1, DEMOTE_F1);
  checkDemotion(B1, DEMOTE_B1);

  // Check promotion caused by filling opposite piece
  checkOpponentEffect(B4, OPP_PROMOTE_B4, OPP_DEMOTE_B4);
  checkOpponentEffect(F3, OPP_PROMOTE_F3, OPP_DEMOTE_F3);
  checkOpponentEffect(B3, OPP_PROMOTE_B3, OPP_DEMOTE_B3);
  checkOpponentEffect(F2, OPP_PROMOTE_F2, OPP_DEMOTE_F2);
  checkOpponentEffect(B2, OPP_PROMOTE_B2, OPP_DEMOTE_B2);
  checkOpponentEffect(F1, OPP_PROMOTE_F1, OPP_DEMOTE_F1);
  checkOpponentEffect(B1, OPP_PROMOTE_B1, OPP_DEMOTE_B1);

  // Check for VCF patterns (XXX_X X_XXX)
  if((result & (1u << PROMOTE_B4)) && line.size() >= 7) {
    if(
      (2 <= pos && pos <= line.size() - 4 && line.lstr.substr(pos - 2, 6) == "000110") ||
      (3 <= pos && pos <= line.size() - 3 && line.lstr.substr(pos - 3, 6) == "001010") ||
      (4 <= pos && pos <= line.size() - 2 && line.lstr.substr(pos - 4, 6) == "001100") ||
      (1 <= pos && pos <= line.size() - 5 && line.lstr.substr(pos - 1, 6) == "001100") ||
      (2 <= pos && pos <= line.size() - 4 && line.lstr.substr(pos - 2, 6) == "010100") ||
      (3 <= pos && pos <= line.size() - 3 && line.lstr.substr(pos - 3, 6) == "011000")) {
      result |= VCF_PATTERN_BIT;
    }
  }

  return result;
}

// Parse a material dc table index into a color pattern string.
std::string parse_index_dc(int index) {
  std::string result;
  int len = 0;

  while(len <= MAX_LINE_LEN && index > P3_OFFSET[len]) {
    ++len;
  }
  --len;
  index -= P3_OFFSET[len];

  for(int i = 0; i < len; ++i) {
    switch(index % 3) {
      case 0:
        result += '.';
        break;
      case 1:
        result += 'X';
        break;
      case 2:
        result += 'O';
        break;
    }
    index /= 3;
  }

  return result;
}

// Return merged double color material information for a given index and rule.
std::string merged_material_info_dc(int index, Rule r) {
  std::string result;
  int count = 0;
  const int8_t (*materialTable)[2][MATERIAL_NB] = (r == FREESTYLE) ? MatTable_F_DC : MatTable_S_DC;

  for(Color c = BLACK; c <= WHITE; ++c) {
    for(Material m = C6; m <= V4; ++m) {
      int count_m = materialTable[index][index_of(c)][m];
      while(count_m-- > 0) {
        result += (count > 0 ? "," : "") + std::to_string(int(m) + index_of(c) * 64);
        ++count;
      }
    }
  }

  // Log an error if the material count exceeds the capacity
  // This message should not be printed.
  if(count > MAT_TABLE_DC_ENTRY_SIZE_HEADER) {
    std::cerr << "material capacity exceeded. " << parse_index_dc(index) << " " << result << std::endl;
  }

  // Pad the result with -1 to meet the required size
  while(count < MAT_TABLE_DC_ENTRY_SIZE_HEADER) {
    result += (count > 0 ? "," : "") + std::to_string(-1);
    ++count;
  }

  return result;
}
