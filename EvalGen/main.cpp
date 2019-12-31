#include "process.h"

int main()
{
    CreateChildProcess("pbrain-embryo19_r.exe");

    WriteToPipe("START 15\n");
    WriteToPipe("INFO max_memory 367001600\n");
    WriteToPipe("INFO timeout_match 600000000\n");
    WriteToPipe("INFO timeout_turn 1000\n");
    WriteToPipe("INFO game_type 0\n");
    WriteToPipe("INFO rule 4\n");
    WriteToPipe("INFO time_left 600000000\n");
    WriteToPipe("BOARD\n");
    WriteToPipe("7,7,2\n");
    WriteToPipe("7,6,1\n");
    WriteToPipe("9,5,2\n");
    WriteToPipe("8,6,1\n");
    WriteToPipe("6,6,2\n");
    WriteToPipe("DONE\n");

    ReadFromPipe();

    return 0;
}
