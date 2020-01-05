/*
 * A multithreaded Renju game record scanner.
 * Call embryo to evaluate the records.
 */ 

#include "thread.h"
#include <iostream>
#include <string>

int main(int argc, char *argv[])
{
    std::string s = argv[1];

    if (argc != 2)
        std::cerr << "invalid argument number" << std::endl;

    else if (s == "-c")
        regulate(Concise);
    
    else if (s == "-d")
        regulate(Detailed);

    else
    {
        load_input();
        launch_threads(atoi(argv[1]));
    }

    return 0;
}
