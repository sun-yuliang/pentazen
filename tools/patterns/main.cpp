#include "generate.h"

#include <bit>
#include <exception>
#include <fstream>
#include <iostream>

int main(int argc, char** argv) {
    static_assert(std::endian::native == std::endian::little);
    if (argc != 2)
    {
        std::cerr << "Usage: pattern-generator OUTPUT\n";
        return 2;
    }
    try
    {
        std::ofstream output;
        output.exceptions(std::ios::failbit | std::ios::badbit);
        output.open(argv[1], std::ios::binary);
        PentaZen::write_patterns(output, PentaZen::Rule::Freestyle);
        if constexpr (PentaZen::BOARD_SIDE == 15)
            PentaZen::write_patterns(output, PentaZen::Rule::Standard);
        output.close();
    }
    catch (const std::exception& error)
    {
        std::cerr << "Cannot generate " << argv[1] << " (" << error.what() << ")\n";
        return 1;
    }
}
