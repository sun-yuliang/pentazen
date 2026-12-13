#include "test.h"

#include <iostream>
#include <string_view>

int main(int argc, char** argv) {
    using namespace PentaZen::Tests;
    const struct Test {
        std::string_view name;
        void (*run)();
    } cases[] = {{"coordinates", coordinates},
                 {"undo", undo},
                 {"openings", openings},
                 {"freestyle", freestyle},
                 {"standard", standard},
                 {"renju", renju},
                 {"gomocup", gomocup},
                 {"move_order", move_order},
                 {"cache", cache},
                 {"clock", clock_budget},
                 {"workers", workers}};
    for (auto test : cases)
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
