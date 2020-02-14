#include "io.h"
#include "line.h"

#include <ctime>

unsigned long get_ms()
{
    return clock() * 1000 / CLOCKS_PER_SEC;
}

int main()
{
    unsigned long t1, t2;

    t1 = get_ms();
    generate(FREESTYLE);
    t2 = get_ms();

    print_table(MAX_LEN);
    std::cout << t2 - t1 << std::endl;

    return 0;
}
