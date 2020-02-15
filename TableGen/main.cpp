#include "io.h"
#include "line.h"
// #include "out.h"

#include <ctime>

unsigned long get_ms()
{
    return clock() * 1000 / CLOCKS_PER_SEC;
}

int main()
{
#if 0
    unsigned long t1, t2;

    t1 = get_ms();
    generate(FREESTYLE);
    t2 = get_ms();

    print_debug(MAX_LEN);
    std::cout << t2 - t1 << std::endl;
#endif

#if 1
    generate(FREESTYLE);
    output_table();
#endif

#if 0
    for (auto &i : MainTable)
        for (auto j : i)
            std::cout << j;
#endif

    return 0;
}
