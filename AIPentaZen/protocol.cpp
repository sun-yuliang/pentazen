/*      _____                __    ______
 *     / ___ \              / /   /___  /
 *    / /__/ /___  ____  __/ /_______/ /    ____  ____
 *   / _____/ __ \/ __ \/_   _/ __  / /    / __ \/ __ \
 *  / /    /  ___/ / / / / /_/ /_/ / /____/  ___/ / / /
 * /_/     \____/_/ /_/ /___/\__,_/______/\____/_/ /_/
 *
 * PentaZen, a Gomoku/Renju playing engine developed by Sun Yuliang.
 */

#include <mutex>
#include <sstream>
#include <thread>

#include "protocol.h"
#include "search.h"
#include "thread.h"
#include "tt.h"

// Global variables
TranspositionTable TT(MAIN_TT_SIZE);
MainThread AI;

namespace {

std::mutex mtx;
bool searching = false;

void to_upper(std::string &str)
{
    for (auto &c : str)
        if (isalpha(c))
            c = toupper(c);
}

// Search wrapper for single thread
void search_st()
{
    if (AI.bd.check_wld_already() == PIECE_NONE)
    {
        searching = true;
        AI.search();
        AI.bd.do_move(AI.bestMove);
        std::cout << rank_of(AI.bestMove) << "," << file_of(AI.bestMove) << std::endl;
        searching = false;
    }
}

// Search wrapper for multi-thread
void search_mt()
{
    if (AI.yxprotocol)
    {
        std::thread searchThread(search_st);
        searchThread.detach();
    }
    else
        search_st();
}

} // namespace

void loop()
{
    std::string cmd;
    std::stringstream ss;
    Move move;
    int num, r, f;
    char comma;

    std::cout << std::string("MESSAGE ") + VERSION << std::endl;
    search_init();
    search_clear();

    while (true)
    {
top:
        std::cin >> cmd;
        to_upper(cmd);

        if (searching)
            AI.stopSearch = true;

        mtx.lock();

        // Piskvork commands
        if (cmd == "START")
        {
            std::cin >> num;
            if (num != BOARD_SIDE)
            {
                std::cout << "ERROR unsupported size" << std::endl;
                goto top;
            }

            AI.bd.reset();
            std::cout << "OK" << std::endl;
        }

        else if (cmd == "TURN")
        {
            std::cin >> r >> comma >> f;
            if (!is_ok(move = make_move(r, f)))
            {
                std::cout << "ERROR invalid input" << std::endl;
                goto top;
            }

            AI.bd.do_move(move);
            search_mt();
        }

        else if (cmd == "BEGIN")
            search_mt();

        else if (cmd == "BOARD")
        {
            std::cin >> cmd;
            to_upper(cmd);

            while (cmd != "DONE")
            {
                ss.clear();
                ss << cmd;
                ss >> r >> comma >> f >> comma >> num;
                if (!is_ok(move = make_move(r, f)))
                {
                    std::cout << "ERROR invalid input" << std::endl;
                    goto top;
                }

                AI.bd.do_move(move);
                std::cin >> cmd;
                to_upper(cmd);
            }

            search_mt();
        }

        else if (cmd == "INFO")
        {
            // Do not check input range. GUI should ensure that.
            std::cin >> cmd;
            to_upper(cmd);

            if (cmd == "TIMEOUT_TURN")
                std::cin >> AI.turnTime;

            else if (cmd == "TIMEOUT_MATCH")
                std::cin >> AI.matchTime;

            else if (cmd == "TIME_LEFT")
                std::cin >> AI.leftTime;

            else if (cmd == "RULE")
            {
                std::cin >> num;
                if (BOARD_SIDE > 15 && num != FREESTYLE)
                {
                    std::cout << "ERROR unsupported rule for this board size" << std::endl;
                    goto top;
                }
                AI.bd.set_rule(Rule(num));
            }
        }

        else if (cmd == "END")
            break;

        else if (cmd == "ABOUT")
            std::cout << "name=\"PentaZen\", version=\"0.3.2\", author=\"Yuliang Sun\", country=\"China\"" << std::endl;

        else if (cmd == "RECTSTART")
            std::cout << "ERROR rectangular board is not supported" << std::endl;

        else if (cmd == "RESTART")
        {
            search_clear();
            AI.bd.reset();
            std::cout << "OK" << std::endl;
        }

        else if (cmd == "TAKEBACK")
        {
            AI.bd.undo_move();
            std::cout << "OK" << std::endl;
        }

        // Yixin board commands
        else if (cmd == "YXBOARD")
        {
            std::cin >> cmd;
            to_upper(cmd);

            while (cmd != "DONE")
            {
                ss.clear();
                ss << cmd;
                ss >> r >> comma >> f >> comma >> num;
                if (!is_ok(move = make_move(r, f)))
                {
                    std::cout << "ERROR invalid input" << std::endl;
                    goto top;
                }

                AI.bd.do_move(move);
                std::cin >> cmd;
                to_upper(cmd);
            }
        }

        else if (cmd == "YXSHOWFORBID")
        {
            std::cout << "FORBID ";

            for (auto m = Move(0); m != MOVE_CAPACITY; ++m)
                if (AI.bd.is_empty(m) && AI.bd.is_foul(m))
                    std::cout << (rank_of(m) < 10 ? "0" : "") << rank_of(m) << (file_of(m) < 10 ? "0" : "") << file_of(m);

            std::cout << "." << std::endl;
        }

        else if (cmd == "YXHASHCLEAR")
            search_clear();

        else if (cmd == "YXSHOWINFO")
            AI.yxprotocol = true;

#ifndef NDEBUG
        // Board test commands
        else if (cmd == "RST")
        {
            AI.bd.reset();
            std::cout << AI.bd << std::endl;
        }

        else if (cmd == "D")
        {
            std::cin >> cmd;
            AI.bd.do_move(cmd);
            std::cout << AI.bd << std::endl;
        }

        else if (cmd == "U")
        {
            AI.bd.undo_move();
            std::cout << AI.bd << std::endl;
        }

        else if (cmd == "P")
            std::cout << AI.bd << std::endl;
#endif
        mtx.unlock();
    }
}
