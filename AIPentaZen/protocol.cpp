/*      _____                __    ______
 *     / ___ \              / /   /___  /
 *    / /__/ /___  ____  __/ /_______/ /    ____  ____
 *   / _____/ __ \/ __ \/_   _/ __  / /    / __ \/ __ \
 *  / /    /  ___/ / / / / /_/ /_/ / /____/  ___/ / / /
 * /_/     \____/_/ /_/ /___/\__,_/______/\____/_/ /_/
 *
 * PentaZen, a Gomoku/Renju playing engine developed by Sun Yuliang.
 */

#include <sstream>
#include <windows.h>

#include "protocol.h"
#include "thread.h"
#include "tt.h"

namespace {

void to_upper(std::string &str)
{
    for (auto &c : str)
        if (isalpha(c))
            c = toupper(c);
}

} // namespace

void loop()
{
    std::string cmd;
    std::stringstream ss;
    Move move;
    int num, r, f;
    char comma;

    // Startup
    sync_cout << std::string("MESSAGE ") + ENGINE_NAME << " " << ENGINE_VERSION << " by " << ENGINE_AUTHOR << sync_endl;
    Threads.set_thread_num(1);
    Threads.clear_history();
    TT.resize(TT_SIZE);
    search_init();

    while (true)
    {
top:
        std::cin >> cmd;
        to_upper(cmd);

        // Terminate the search no matter what command is received
        Threads.terminate = true;

        // Wait until all threads stop searching
        for (auto &i : Threads)
            while (i->searching)
                Sleep(1);   // Not a good way

        // Piskvork commands
        if (cmd == "START")
        {
            std::cin >> num;
            if (num != BOARD_SIDE)
            {
                sync_cout << "ERROR unsupported size" << sync_endl;
                goto top;
            }

            Threads.reset();
            sync_cout << "OK" << sync_endl;
        }

        else if (cmd == "TURN")
        {
            std::cin >> r >> comma >> f;
            if (!is_ok(move = make_move(r, f)))
            {
                sync_cout << "ERROR invalid input" << sync_endl;
                goto top;
            }

            Threads.do_move(move);
            Threads.think_and_move();
        }

        else if (cmd == "BEGIN")
            Threads.think_and_move();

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
                    sync_cout << "ERROR invalid input" << sync_endl;
                    goto top;
                }

                Threads.do_move(move);
                std::cin >> cmd;
                to_upper(cmd);
            }

            Threads.think_and_move();
        }

        else if (cmd == "INFO")
        {
            // Do not check input range. GUI should ensure that.
            std::cin >> cmd;
            to_upper(cmd);

            if (cmd == "TIMEOUT_TURN")
                std::cin >> Threads.timeoutTurn;

            else if (cmd == "TIMEOUT_MATCH")
                std::cin >> Threads.timeoutMatch;

            else if (cmd == "TIME_LEFT")
                std::cin >> Threads.timeLeft;

            else if (cmd == "RULE")
            {
                std::cin >> num;
                if (BOARD_SIDE > 15 && num != FREESTYLE)
                {
                    sync_cout << "ERROR unsupported rule for this board size" << sync_endl;
                    goto top;
                }
                Threads.set_rule(Rule(num));
            }

            else if (cmd == "HASH_SIZE")
            {
                UInt64 kb;
                std::cin >> kb;
                TT.resize(kb / 2048);
            }

            else if (cmd == "THREAD_NUM")
            {
                std::cin >> num;
                Threads.set_thread_num(num);
            }
        }

        else if (cmd == "END")
            break;

        else if (cmd == "ABOUT")
            sync_cout << "name=\"" << ENGINE_NAME << "\", version=\"" << ENGINE_VERSION << "\", author=\"" << ENGINE_AUTHOR << "\", country=\"China\"" << sync_endl;

        else if (cmd == "RECTSTART")
            sync_cout << "ERROR rectangular board is not supported" << sync_endl;

        else if (cmd == "RESTART")
        {
            Threads.reset();
            sync_cout << "OK" << sync_endl;
        }

        else if (cmd == "TAKEBACK")
        {
            Threads.undo_move();
            sync_cout << "OK" << sync_endl;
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
                    sync_cout << "ERROR invalid input" << sync_endl;
                    goto top;
                }

                Threads.do_move(move);
                std::cin >> cmd;
                to_upper(cmd);
            }
        }

        else if (cmd == "YXSHOWFORBID")
        {
            sync_cout << "FORBID ";

            for (auto m = Move(0); m != MOVE_CAPACITY; ++m)
                if (Threads.is_empty(m) && Threads.is_foul(m))
                    std::cout << (rank_of(m) < 10 ? "0" : "") << rank_of(m) << (file_of(m) < 10 ? "0" : "") << file_of(m);

            std::cout << "." << sync_endl;
        }

        else if (cmd == "YXHASHCLEAR")
        {
            TT.clear();
            Threads.clear_history();    // Clear TT and histories
        }

        else if (cmd == "YXSHOWINFO")
        {
            Threads.yxprotocol = true;
            sync_cout << "MESSAGE INFO MAX_HASH_SIZE 24\n" << "MESSAGE INFO MAX_THREAD_NUM 12" << sync_endl;
        }
#ifndef NDEBUG
        // Board test commands
        else if (cmd == "RST")
        {
            Threads.reset();
            sync_cout << Threads.main()->bd << sync_endl;
        }

        else if (cmd == "D")
        {
            std::cin >> cmd;
            Threads.do_move(cmd);
            sync_cout << Threads.main()->bd << sync_endl;
        }

        else if (cmd == "U")
        {
            Threads.undo_move();
            sync_cout << Threads.main()->bd << sync_endl;
        }

        else if (cmd == "P")
            sync_cout << Threads.main()->bd << sync_endl;
#endif
    }
}
