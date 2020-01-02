#include "thread.h"
#include "process.h"
#include <iostream>
#include <string>
#include <vector>
#include <deque>
#include <thread>
#include <mutex>

constexpr int MOVE_MIN = 11;

static std::deque<std::string> Record;
static std::mutex Mutex;

void regulate_input()
{
    std::vector<std::string> svec;
    std::string line, tmp;

    while (getline(std::cin, line))
    {
        if (line.size() <= 2 || line.substr(0, 2) != "h8")
            continue;

        svec.clear();
        tmp.clear();
        line += " ";

        // generate svec
        for (auto i : line)
        {
            tmp += i;
            if (isspace(i))
            {
                svec.emplace_back(tmp);
                tmp.clear();
            }
        }

        // output svec
        if (svec.size() >= MOVE_MIN)
        {
            // for (auto i : svec)
            //     std::cout << i;
            // std::cout << std::endl;

            for (auto i = MOVE_MIN; i != svec.cend() - svec.cbegin() + 1; ++i)
            {
                for (auto j = svec.cbegin(); j != svec.cbegin() + i; ++j)
                    std::cout << *j;
                std::cout << std::endl;
            }
        }
    }
}

void load_input()
{
    std::string line;
    while (getline(std::cin, line))
        if (line.size() > 0)
            Record.emplace_back(line);
}

static void parse_input(std::vector<std::string> &out, const std::string &in)
{
    std::string tmp;
    int r, f;

    for (auto i : in)
    {
        if (isspace(i))
        {
            r = stoi(tmp.substr(1, tmp.size() - 1)) - 1;
            f = tmp.c_str()[0] - 'a';
            tmp = std::to_string(f) + "," + std::to_string(r) + "," + std::to_string(out.size() % 2 + 1) + "\n";
            out.emplace_back(tmp);
            tmp.clear();
        }
        else
            tmp += i;
    }
}

static void send_init(ChildProcess &cp)
{
    cp.exec_cmd("START 15\n", 0);
    cp.exec_cmd("INFO max_memory 600000000\n", 0);
    cp.exec_cmd("INFO timeout_match 315360000\n", 0);
    cp.exec_cmd("INFO timeout_turn 315360000\n", 0);
    cp.exec_cmd("INFO game_type 0\n", 0);
    cp.exec_cmd("INFO rule 4\n", 0);
    cp.exec_cmd("INFO time_left 315360000\n", 0);
    cp.exec_cmd("INFO max_node 10000000\n", 0);
    cp.exec_cmd("yxhashclear\n", 10);
}

static void send_board(ChildProcess &cp, const std::string &bd)
{
    std::vector<std::string> svec;
    parse_input(svec, bd);
    cp.exec_cmd("BOARD\n", 0);
    for (auto i : svec)
        cp.exec_cmd(i, 0);
    cp.exec_cmd("DONE\n", 0);
}

static void scan(const int tnum)
{
    ChildProcess cp(tnum);
    std::string keyw = "MESSAGE";
    std::string bd, res;

    while (true)
    {
        // read board from Record
        Mutex.lock();
        if (!Record.size())
            break;
        bd = Record.front();
        Record.pop_front();
        Mutex.unlock();

        // call embryo
        cp.start("pbrain-embryo2946r.exe");
        Mutex.lock();
        std::cerr << "launch thread " << tnum << std::endl;
        Mutex.unlock();

        // send commands to embryo
        send_init(cp);
        send_board(cp, bd);
        read_pipe(cp, res, keyw);

        // output result
        Mutex.lock();
        std::cerr << "finish thread " << tnum << " " << res << std::endl;
        std::cerr << Record.size() << " records remaining" << std::endl;
        std::cout << bd << res << std::endl;
        Mutex.unlock();
    }
}

void launch_threads(const int thread_num)
{
    std::vector<std::thread> thvec;

    for (auto i = 0; i < thread_num; ++i)
        thvec.emplace_back(std::thread(scan, i));

    for (auto i = 0; i < thread_num; ++i)
        thvec[i].join();
}
