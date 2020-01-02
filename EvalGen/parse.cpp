#include "parse.h"
#include <iostream>
#include <fstream>

void remove_line_break(std::string &s)
{
    std::string::size_type pos;
    while ((pos = s.find("\n")) != std::string::npos)
        s.erase(pos);
}

void to_regulated_input()
{
    std::string line;
    std::ifstream ifile("in.txt");

    getline(ifile, line);
    std::cout << line << std::endl;
}

void to_piskvork_board_cmd(std::vector<std::string> &vec, const std::string s)
{
    ;
}
