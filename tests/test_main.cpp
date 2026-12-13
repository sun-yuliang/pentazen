#include "test.h"

#include <exception>
#include <iostream>
#include <string_view>

int main(int argc, char** argv) {
    using namespace PentaZen::Tests;
    struct Test {
        std::string_view name;
        void (*run)();
    };
    constexpr Test CASES[] = {{"coordinates", coordinates},
                              {"undo", undo},
                              {"openings", openings},
                              {"freestyle", freestyle},
                              {"standard", standard},
                              {"renju", renju},
                              {"gomocup", gomocup},
                              {"move_order", move_order},
                              {"forced_moves", forced_moves},
                              {"fixed_depth", fixed_depth},
                              {"vcf", continuous_fours},
                              {"cache", cache},
                              {"cache_distance", cache_distance},
                              {"clock", clock_budget},
                              {"workers", workers}};
    for (const auto& test : CASES)
    {
        if (argc != 2 || argv[1] != test.name)
            continue;
        try
        {
            test.run();
            return 0;
        }
        catch (const std::exception& error)
        {
            std::cerr << test.name << " failed at " << error.what() << '\n';
            return 1;
        }
    }
    std::cerr << "Expected one test name\n";
    return 2;
}
