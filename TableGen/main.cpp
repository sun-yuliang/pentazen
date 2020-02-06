#include "line.h"

#include <ctime>

unsigned long get_ms()
{
    return clock() * 1000 / CLOCKS_PER_SEC;
}

int main()
{
    int t1 = get_ms(), t2;

    generate(15);

    t2 = get_ms();
    std::cout << t2 - t1 << std::endl;

    print_table(15);

    return 0;
}
