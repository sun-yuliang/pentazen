#include "protocol/gomocup.h"

#include <exception>
#include <iostream>

int main() {
    std::cin.tie(nullptr);
    try
    {
        PentaZen::run_protocol(std::cin, std::cout);
        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << "PentaZen could not continue (" << error.what() << ")\n";
        return 1;
    }
}
