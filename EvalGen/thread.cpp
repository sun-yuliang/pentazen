#include "thread.h"
#include "process.h"
#include <iostream>
#include <string>
#include <vector>
#include <thread>
#include <mutex>

static std::mutex mtx;

static void t_input()
{
    ;
}

static void t_output()
{
    ;
}

static void t_scan(std::string &res, const int num)
{
    ChildProcess cp(num);
    std::string keyw = "MESSAGE";

    cp.start("pbrain-embryo2946r.exe");
    cp.exec_cmd("START 15\n");
    cp.exec_cmd("INFO max_memory 600000000\n");
    cp.exec_cmd("INFO timeout_match 100000000\n");
    cp.exec_cmd("INFO timeout_turn 2000000\n");
    cp.exec_cmd("INFO game_type 0\n");
    cp.exec_cmd("INFO rule 4\n");
    cp.exec_cmd("INFO time_left 100000000\n");
    cp.exec_cmd("INFO max_node 100000000\n");
    cp.exec_cmd("yxhashclear\n");
    cp.exec_cmd("BOARD\n");
    cp.exec_cmd("7,7,2\n");
    cp.exec_cmd("7,6,1\n");
    cp.exec_cmd("9,5,2\n");
    cp.exec_cmd("8,6,1\n");
    cp.exec_cmd("6,6,2\n");
    cp.exec_cmd("DONE\n");
    read_pipe(cp, res, keyw);

    mtx.lock();
    std::cout << "thread " << num << std::endl << res << std::endl;
    mtx.unlock();
}

void manage_thread(const int thread_num)
{
    std::vector<std::thread> thvec;
    std::vector<std::string> res;

    for (auto i = 0; i < thread_num; ++i)
        res.emplace_back("");

    for (auto i = 0; i < thread_num; ++i)
        thvec.emplace_back(std::thread(t_scan, std::ref(res[i]), i));

    for (auto i = 0; i < thread_num; ++i)
        thvec[i].join();
}
