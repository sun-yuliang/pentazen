#include "thread.h"
#include "process.h"
#include <iostream>
#include <string>
#include <vector>
#include <deque>
#include <algorithm>
#include <thread>
#include <mutex>
#include <ctime>

namespace {

    constexpr int MOVE_MIN = 11;

    unsigned long StartTime, CurrentTime, RecordNumber;

    std::deque<std::string> Record;
    std::vector<std::string> Buffer;
    std::mutex Mutex;
    
    unsigned long get_ms()
    {
        return clock() * 1000 / CLOCKS_PER_SEC;
    }

    template <typename T>
    void sort_and_unique(std::vector<T> &vec)
    {
        std::sort(vec.begin(), vec.end());
        auto pos = std::unique(vec.begin(), vec.end());
        vec.erase(pos, vec.end());
    }

    void parse_input(std::vector<std::string> &out, const std::string &in)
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

    void send_init(ChildProcess &cp)
    {
        cp.exec_cmd("START 15\n", 1);
        cp.exec_cmd("INFO max_memory 367001600\n", 1);
        cp.exec_cmd("INFO timeout_match 315360000\n", 1);
        cp.exec_cmd("INFO timeout_turn 315360000\n", 1);
        cp.exec_cmd("INFO game_type 0\n", 1);
        cp.exec_cmd("INFO rule 4\n", 1);
        cp.exec_cmd("INFO time_left 315360000\n", 1);
        cp.exec_cmd("INFO max_node 100000000\n", 1);
        cp.exec_cmd("yxhashclear\n", 10);
    }

    void send_board(ChildProcess &cp, const std::string &bd)
    {
        std::vector<std::string> svec;
        parse_input(svec, bd);
        cp.exec_cmd("BOARD\n", 1);
        for (auto i : svec)
            cp.exec_cmd(i, 1);
        cp.exec_cmd("DONE\n", 0);
    }

    void scan(const int tnum)
    {
        ChildProcess cp(tnum);
        std::string keyw = "MESSAGE";
        std::string bd, res;

        while (true)
        {
            // read board from Record
            Mutex.lock();
            if (Record.empty())
            {
                Mutex.unlock();
                return;
            }
            bd = Record.front();
            Record.pop_front();
            Buffer.emplace_back(bd);
            Mutex.unlock();

            // call embryo
            cp.start("pbrain-embryo2946r.exe");

            // send commands to embryo
            send_init(cp);
            send_board(cp, bd);
            read_pipe(cp, res, keyw);

            // output result
            Mutex.lock();

            auto pos = std::find(Buffer.cbegin(), Buffer.cend(), bd);
            if (pos != Buffer.cend())
                Buffer.erase(pos);
            CurrentTime = get_ms();

            for (auto i = 0; i < 100 * (RecordNumber - Record.size() - Buffer.size()) / RecordNumber + 1; ++i)
            {
                if (i > 0)
                    std::cerr << ".";
                if (i % 10 == 0)
                    std::cerr << i;
            }
            std::cerr << std::endl << "thread " << tnum << " " << res << std::endl;
            std::cerr << Record.size() + Buffer.size() << " records remaining " << std::endl;
            std::cerr << "total time cost " << (CurrentTime - StartTime) / 1000.0 << "s" << std::endl;
            std::cout << bd << res << std::endl;

            Mutex.unlock();
        }
    }
}

void regulate(const RegulateType RT)
{
    std::vector<std::string> rvec, svec, res;
    std::string line, tmp;

    // read in records
    while (getline(std::cin, line))
    {
        if (line.size() <= 2 || line.substr(0, 2) != "h8")
            continue;
        if (!isspace(line[line.size() - 1]))
            line += " ";
        rvec.emplace_back(line);
    }

    for (auto i : rvec)
    {
        // generate svec
        svec.clear();
        tmp.clear();
        for (auto j : i)
        {
            tmp += j;
            if (isspace(j))
            {
                svec.emplace_back(tmp);
                tmp.clear();
            }
        }

        // generate res
        if (svec.size() >= MOVE_MIN)
        {
            if (RT == Concise)
            {
                tmp.clear();
                for (auto j : svec)
                    tmp += j;
                tmp += "\n";
                res.emplace_back(tmp);
            }
            else if (RT == Detailed)
            {
                for (auto j = MOVE_MIN; j != svec.cend() - svec.cbegin() + 1; ++j)
                {
                    tmp.clear();
                    for (auto k = svec.cbegin(); k != svec.cbegin() + j; ++k)
                        tmp += *k;
                    tmp += "\n";
                    res.emplace_back(tmp);
                }
            }
        }
    }

    // output res
    sort_and_unique(res);
    for (auto i : res)
        std::cout << i;
}

void load_input()
{
    std::string line;
    while (getline(std::cin, line))
        if (line.size() > 0)
            Record.emplace_back(line);
    RecordNumber = Record.size();
    std::cerr << "loaded " << RecordNumber << " records" << std::endl;
}

void launch_threads(const int thread_num)
{
    std::vector<std::thread> tvec;
    StartTime = get_ms();

    for (auto i = 0; i < thread_num; ++i)
        tvec.emplace_back(std::thread(scan, i));

    for (auto i = tvec.begin(); i != tvec.end(); ++i)
        i->join();
}
