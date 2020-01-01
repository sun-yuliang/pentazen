#include "process.h"
#include <fstream>

int main()
{
    ChildProcess cp0(0), cp1(1);
    std::string rec0, rec1;

    cp0.start("pbrain-embryo2946r.exe");
    cp1.start("pbrain-embryo2946r.exe");

    WriteToProcess(cp0, "START 15\n");
    WriteToProcess(cp0, "INFO max_memory 600000000\n");
    WriteToProcess(cp0, "INFO timeout_match 100000000\n");
    WriteToProcess(cp0, "INFO timeout_turn 2000000\n");
    WriteToProcess(cp0, "INFO game_type 0\n");
    WriteToProcess(cp0, "INFO rule 4\n");
    WriteToProcess(cp0, "INFO time_left 100000000\n");
    WriteToProcess(cp0, "INFO max_node 10000000\n");
    WriteToProcess(cp0, "yxhashclear\n");
    WriteToProcess(cp0, "BOARD\n");
    WriteToProcess(cp0, "7,7,2\n");
    WriteToProcess(cp0, "7,6,1\n");
    WriteToProcess(cp0, "9,5,2\n");
    WriteToProcess(cp0, "8,6,1\n");
    WriteToProcess(cp0, "6,6,2\n");
    WriteToProcess(cp0, "DONE\n");

    WriteToProcess(cp1, "START 15\n");
    WriteToProcess(cp1, "INFO max_memory 600000000\n");
    WriteToProcess(cp1, "INFO timeout_match 100000000\n");
    WriteToProcess(cp1, "INFO timeout_turn 2000000\n");
    WriteToProcess(cp1, "INFO game_type 0\n");
    WriteToProcess(cp1, "INFO rule 4\n");
    WriteToProcess(cp1, "INFO time_left 100000000\n");
    WriteToProcess(cp1, "INFO max_node 10000000\n");
    WriteToProcess(cp1, "yxhashclear\n");
    WriteToProcess(cp1, "BOARD\n");
    WriteToProcess(cp1, "7,7,2\n");
    WriteToProcess(cp1, "7,6,1\n");
    WriteToProcess(cp1, "9,5,2\n");
    WriteToProcess(cp1, "8,6,1\n");
    WriteToProcess(cp1, "DONE\n");

    ReadFromProcess(cp0, rec0);
    ReadFromProcess(cp1, rec1);

    std::cout << rec0 << std::endl;
    std::cout << rec1 << std::endl;


    WriteToProcess(cp0, "START 15\n");
    WriteToProcess(cp0, "INFO max_memory 600000000\n");
    WriteToProcess(cp0, "INFO timeout_match 100000000\n");
    WriteToProcess(cp0, "INFO timeout_turn 2000000\n");
    WriteToProcess(cp0, "INFO game_type 0\n");
    WriteToProcess(cp0, "INFO rule 4\n");
    WriteToProcess(cp0, "INFO time_left 100000000\n");
    WriteToProcess(cp0, "INFO max_node 10000000\n");
    WriteToProcess(cp0, "yxhashclear\n");
    WriteToProcess(cp0, "BOARD\n");
    WriteToProcess(cp0, "7,7,2\n");
    WriteToProcess(cp0, "7,6,1\n");
    WriteToProcess(cp0, "9,5,2\n");
    WriteToProcess(cp0, "8,6,1\n");
    WriteToProcess(cp0, "6,6,2\n");
    WriteToProcess(cp0, "DONE\n");

    WriteToProcess(cp1, "START 15\n");
    WriteToProcess(cp1, "INFO max_memory 600000000\n");
    WriteToProcess(cp1, "INFO timeout_match 100000000\n");
    WriteToProcess(cp1, "INFO timeout_turn 2000000\n");
    WriteToProcess(cp1, "INFO game_type 0\n");
    WriteToProcess(cp1, "INFO rule 4\n");
    WriteToProcess(cp1, "INFO time_left 100000000\n");
    WriteToProcess(cp1, "INFO max_node 10000000\n");
    WriteToProcess(cp1, "yxhashclear\n");
    WriteToProcess(cp1, "BOARD\n");
    WriteToProcess(cp1, "7,7,2\n");
    WriteToProcess(cp1, "7,6,1\n");
    WriteToProcess(cp1, "9,5,2\n");
    WriteToProcess(cp1, "8,6,1\n");
    WriteToProcess(cp1, "DONE\n");

    ReadFromProcess(cp0, rec0);
    ReadFromProcess(cp1, rec1);

    std::cout << rec0 << std::endl;
    std::cout << rec1 << std::endl;

    return 0;
}
