/*      _____                __    ______
 *     / ___ \              / /   /___  /
 *    / /__/ /___  ____  __/ /_______/ /    ____  ____
 *   / _____/ __ \/ __ \/_   _/ __  / /    / __ \/ __ \
 *  / /    /  ___/ / / / / /_/ /_/ / /____/  ___/ / / /
 * /_/     \____/_/ /_/ /___/\__,_/______/\____/_/ /_/
 *
 * PentaZen pattern generator, by Sun Yuliang.
 */

// TODO
// 1. Deprecate pattern table header.
// 2. Support command line argument for material header generation.

#include "line.h"

// Global material table
int8_t MatTable_F[MAT_TABLE_SIZE][MATERIAL_NB];
int8_t MatTable_S[MAT_TABLE_SIZE][MATERIAL_NB];

// Global double color material table
int8_t MatTable_F_DC[MAT_TABLE_DC_SIZE][2][MAT_TABLE_DC_ENTRY_SIZE];
int8_t MatTable_S_DC[MAT_TABLE_DC_SIZE][2][MAT_TABLE_DC_ENTRY_SIZE];

namespace {

  // Output material and position infomation to a header file
  void output_material_position_to_header() {
    Line line;

    std::string table_name = TARGET_RULE == FREESTYLE ? "Pattern_f" : "Pattern_s";

    std::cout << "#include <stdint.h>" << std::endl << std::endl;
    std::cout << "static uint32_t " << table_name << "[" << MAT_TABLE_SIZE << "][" << MAX_LINE_LEN + 1 << "] = { ";

    for(int i = 0; i <= MAX_LINE_LEN; ++i) {
      for(int j = 0; j != (1 << i); ++j) {
        line.set(j, i);
        std::cout << (i != 0 ? ",\n" : "\n") << "    { " << merged_material_info(line, TARGET_RULE);

        for(int k = line.size() - 1; k >= 0; --k) {
          std::cout << ", " << merged_position_info(line, k, TARGET_RULE);
        }
        std::cout << " }";
      }
    }
    std::cout << "\n};" << std::endl;
  }

  // Output material information to a header file
  void output_material_to_header() {
    Line line;

    std::string table_name = TARGET_RULE == FREESTYLE ? "Material_f" : "Material_s";

    std::cout << "#include <stdint.h>" << std::endl;
    std::cout << "static uint32_t " << table_name << "[" << MAT_TABLE_SIZE << "] = {";

    for(int i = 0; i <= MAX_LINE_LEN; ++i) {
      for(int j = 0; j != (1 << i); ++j) {
        line.set(j, i);
        std::cout << (i != 0 ? ", " : " ") << merged_material_info(line, TARGET_RULE);
      }
    }
    std::cout << "};";
  }

  // Output double color material information to a header file
  void output_material_dc_to_header() {
    std::string table_name = TARGET_RULE == FREESTYLE ? "MaterialF" : "MaterialS";

    std::cout << "#pragma once\n" << "#include <stdint.h>\n";
    std::cout << "static int8_t " << table_name << "[" << MAT_TABLE_DC_SIZE << "][" << MAT_TABLE_DC_ENTRY_SIZE_HEADER
              << "] = {";

    for(int i = 0; i < MAT_TABLE_DC_SIZE; ++i) {
      std::cout << (i != 0 ? "," : "") << "{" << merged_material_info_dc(i, TARGET_RULE) << "}";
    }
    std::cout << "};";
  }

  void print_mat_table() {
    Line line;
    int len = 15, lineMax = 1 << len;

    for(int i = 0; i < len; ++i) {
      std::cout << " ";
    }
    std::cout << " C6 C5 F4 B4 F3 B3 F2 B2 F1 B1 V4\n";

    const int8_t (*matTable)[MATERIAL_NB] = TARGET_RULE == FREESTYLE ? MatTable_F : MatTable_S;

    for(int i = 0; i < lineMax; ++i) {
      line.set(i, len);
      std::cout << line;

      for(int m = 0; m < MATERIAL_NB; ++m) {
        std::cout << "  " << static_cast<int>(matTable[line.index()][m]);
      }
      std::cout << "\n";
    }
  }

  void print_mat_table_dc_helper(Color* colorArr, int len, int lenRemain) {
    if(lenRemain <= 0) {
      for(int i = 0; i < len; ++i)
        std::cout << colorArr[i];

      int index = get_mat_table_dc_index(colorArr, 0, len);
      const int8_t (*matTableDC)[2][MAT_TABLE_DC_ENTRY_SIZE] = TARGET_RULE == FREESTYLE ? MatTable_F_DC : MatTable_S_DC;

      for(int m = 0; m < MATERIAL_NB; ++m) {
        std::cout << "  " << static_cast<int>(matTableDC[index][index_of(BLACK)][m]);
      }
      std::cout << " |";
      for(int m = 0; m < MATERIAL_NB; ++m) {
        std::cout << "  " << static_cast<int>(matTableDC[index][index_of(WHITE)][m]);
      }
      std::cout << "\n";

      return;
    }

    for(Color c = EMPTY; c < COLOR_NB; ++c) {
      colorArr[lenRemain - 1] = c;
      print_mat_table_dc_helper(colorArr, len, lenRemain - 1);
    }
  }

  // Print the double color material table
  void print_mat_table_dc() {
    Color colorArr[15] = {EMPTY};
    int len = 11;

    for(int i = 0; i < len; ++i) {
      std::cout << " ";
    }
    std::cout << " C6 C5 F4 B4 F3 B3 F2 B2 F1 B1 V4 | C6 C5 F4 B4 F3 B3 F2 B2 F1 B1 V4\n";
    print_mat_table_dc_helper(colorArr, len, len);
  }

}  // namespace

int main() {
  generate_mat_table();
  generate_mat_table_dc();

  // output_material_position_to_header();
  // output_material_to_header();
  output_material_dc_to_header();

  // print_mat_table();
  // print_mat_table_dc();

  return 0;
}
