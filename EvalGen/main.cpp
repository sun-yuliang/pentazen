/*
 * A multithreaded Renju game record scanner.
 * Call embryo to evaluate the records.
 */ 

#include "thread.h"
#include <iostream>

int main(int argc, char *argv[])
{
    // regulate_input();
    load_input();
    launch_threads(atoi(argv[1]));

    return 0;
}
