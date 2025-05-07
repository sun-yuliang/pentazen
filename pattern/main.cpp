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

#include <iostream>

// Global material table
int8_t MatTable_F[MAT_TABLE_SIZE][MATERIAL_NB];
int8_t MatTable_S[MAT_TABLE_SIZE][MATERIAL_NB];

// Global double color material table
int8_t MatTable_F_DC[MAT_TABLE_DC_SIZE][2][MAT_TABLE_DC_ENTRY_SIZE];
int8_t MatTable_S_DC[MAT_TABLE_DC_SIZE][2][MAT_TABLE_DC_ENTRY_SIZE];

namespace {

  // Output the whole table in c header file format
  void output_to_c_header_file() {
    Line line;

    std::string table_name = TARGET_RULE == FREESTYLE ? "Pattern_f" : "Pattern_s";

    std::cout << "#include <stdint.h>" << std::endl << std::endl;
    std::cout << "static uint32_t " << table_name << "[" << MAT_TABLE_SIZE << "][" << MAX_LINE_LEN + 1 << "] = { ";

    for(auto i = 0; i <= MAX_LINE_LEN; ++i)
      for(auto j = 0; j != (1 << i); ++j) {
        line.set(j, i);
        std::cout << (i != 0 ? ",\n" : "\n") << "    { " << merged_material_info(line, TARGET_RULE);

        for(auto i = line.size() - 1; i >= 0; --i)
          std::cout << ", " << merged_position_info(line, i, TARGET_RULE);

        std::cout << " }";
      }

    std::cout << "\n};" << std::endl;
  }

  void output_to_c_header_file_material_only() {
    Line line;

    std::string table_name = TARGET_RULE == FREESTYLE ? "Material_f" : "Material_s";

    std::cout << "#include <stdint.h>" << std::endl;
    std::cout << "static uint32_t " << table_name << "[" << MAT_TABLE_SIZE << "] = {";

    for(auto i = 0; i <= MAX_LINE_LEN; ++i)
      for(auto j = 0; j != (1 << i); ++j) {
        line.set(j, i);
        std::cout << (i != 0 ? ", " : " ") << merged_material_info(line, TARGET_RULE);
      }

    std::cout << "};";
  }

  void output_to_header_material_dc() {
    std::string table_name = TARGET_RULE == FREESTYLE ? "MaterialF" : "MaterialS";

    std::cout << "#pragma once\n" << "#include <stdint.h>\n";
    std::cout << "static int8_t " << table_name << "[" << MAT_TABLE_DC_SIZE << "][" << MAT_TABLE_DC_ENTRY_SIZE_HEADER
              << "] = {";

    for(auto i = 0; i < MAT_TABLE_DC_SIZE; ++i)
      std::cout << (i != 0 ? "," : "") << "{" << merged_material_info_dc(i, TARGET_RULE) << "}";

    std::cout << "};";
  }

  void print_mat_table() {
    Line line;
    int len = 15, lineMax = 1 << len;

    for(auto i = 0; i < len; ++i)
      std::cout << " ";
    std::cout << " C6 C5 F4 B4 F3 B3 F2 B2 F1 B1 V4\n";

    for(auto i = 0; i < lineMax; ++i) {
      line.set(i, len);
      std::cout << line;

      if(TARGET_RULE == FREESTYLE)
        for(auto m = 0; m != MATERIAL_NB; ++m)
          std::cout << "  " << int(MatTable_F[line.index()][m]);
      else
        for(auto m = 0; m != MATERIAL_NB; ++m)
          std::cout << "  " << int(MatTable_S[line.index()][m]);

      std::cout << "\n";
    }
  }

  Color colorArr[15] = {EMPTY};

  void print_mat_table_dc_helper(int len, int lenRemain) {
    if(lenRemain <= 0) {
      for(auto i = 0; i < len; ++i)
        std::cout << colorArr[i];

      int index = get_mat_table_dc_index(colorArr, 0, len);

      if(TARGET_RULE == FREESTYLE) {
        for(auto m = 0; m != MATERIAL_NB; ++m)
          std::cout << "  " << int(MatTable_F_DC[index][index_of(BLACK)][m]);
        std::cout << " |";
        for(auto m = 0; m != MATERIAL_NB; ++m)
          std::cout << "  " << int(MatTable_F_DC[index][index_of(WHITE)][m]);
      } else {
        for(auto m = 0; m != MATERIAL_NB; ++m)
          std::cout << "  " << int(MatTable_S_DC[index][index_of(BLACK)][m]);
        std::cout << " |";
        for(auto m = 0; m != MATERIAL_NB; ++m)
          std::cout << "  " << int(MatTable_S_DC[index][index_of(WHITE)][m]);
      }
      std::cout << "\n";

      return;
    }

    for(auto c = EMPTY; c != COLOR_NB; ++c) {
      colorArr[lenRemain - 1] = c;
      print_mat_table_dc_helper(len, lenRemain - 1);
    }
  }

  void print_mat_table_dc() {
    int len = 11;
    for(auto i = 0; i < len; ++i)
      std::cout << " ";
    std::cout << " C6 C5 F4 B4 F3 B3 F2 B2 F1 B1 V4 | C6 C5 F4 B4 F3 B3 F2 B2 F1 B1 V4\n";
    print_mat_table_dc_helper(len, len);
  }

}  // namespace

int main() {
  generate_mat_table();
  generate_mat_table_dc();

  // output_to_c_header_file();
  // output_to_c_header_file_material_only();
  output_to_header_material_dc();

  // print_mat_table();
  // print_mat_table_dc();

  return 0;
}
