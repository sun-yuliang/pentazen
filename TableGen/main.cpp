#include "io.h"
#include "line.h"

#include <ctime>

unsigned long get_ms()
{
    return clock() * 1000 / CLOCKS_PER_SEC;
}

int main()
{
#if 1

    generate(FREESTYLE);
    output_table();

#else

    unsigned long t1, t2;

    t1 = get_ms();
    generate(FREESTYLE);
    t2 = get_ms();

    print_debug(15);
    std::cout << t2 - t1;

#endif

    return 0;
}
