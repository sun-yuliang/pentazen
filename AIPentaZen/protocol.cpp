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

#include "protocol.h"
#include "search.h"

namespace {

void to_upper(std::string &str)
{
    for (auto &c : str)
        if (isalpha(c))
            c = toupper(c);
}

} // namespace

void loop(Board &bd)
{
    std::string cmd;
    std::stringstream ss;
    Search ai;
    Move move;
    int num, r, f;
    char comma;

    while (true)
    {
top:
        std::cin >> cmd;
        to_upper(cmd);

        // Piskvork commands.
        if (cmd == "START")
        {
            std::cin >> num;
            if (num != BOARD_SIDE)
            {
                std::cout << "ERROR unsupported size" << std::endl;
                goto top;
            }

            bd.reset();

            if (OUTPUT_MESSAGE)
                std::cout << std::string("MESSAGE ") + VERSION + " :-)" << std::endl;
            std::cout << "OK" << std::endl;
        }

        else if (cmd == "TURN")
        {
            std::cin >> f >> comma >> r;

            if (!is_ok(move = make_move(r, f)))
            {
                std::cout << "ERROR invalid input" << std::endl;
                goto top;
            }

            bd.do_move(move);
            move = ai.search(bd);
            bd.do_move(move);

            std::cout << file_of(move) << "," << rank_of(move) << std::endl;
        }

        else if (cmd == "BEGIN")
        {
            move = ai.search(bd);
            bd.do_move(move);

            std::cout << file_of(move) << "," << rank_of(move) << std::endl;
        }

        else if (cmd == "BOARD")
        {
            std::cin >> cmd;
            to_upper(cmd);

            while (cmd != "DONE")
            {
                ss.clear();
                ss << cmd;
                ss >> f >> comma >> r >> comma >> num;

                if (!is_ok(move = make_move(r, f)))
                {
                    std::cout << "ERROR invalid input" << std::endl;
                    goto top;
                }

                bd.do_move(move);

                std::cin >> cmd;
                to_upper(cmd);
            };

            move = ai.search(bd);
            bd.do_move(move);

            std::cout << file_of(move) << "," << rank_of(move) << std::endl;
        }

        else if (cmd == "INFO")
        {
            // Do not check input range. GUI should ensure that.
            std::cin >> cmd;
            to_upper(cmd);

            if (cmd == "TIMEOUT_TURN")
                std::cin >> ai.turnTime;

            else if (cmd == "TIMEOUT_MATCH")
                std::cin >> ai.matchTime;

            else if (cmd == "MAX_MEMORY")
                std::cin >> ai.maxMemory;

            else if (cmd == "TIME_LEFT")
                std::cin >> ai.leftTime;

            else if (cmd == "RULE")
            {
                std::cin >> num;

                if (BOARD_SIDE > 15 && num != FREESTYLE)
                {
                    std::cout << "ERROR unsupported rule for this board size" << std::endl;
                    goto top;
                }

                bd.set_rule(Rule(num));
            }
        }

        else if (cmd == "END")
            break;

        else if (cmd == "ABOUT")
            std::cout << "name=\"PentaZen\", version=\"0.3.0\", author=\"Yuliang Sun\", country=\"China\"" << std::endl;

        else if (cmd == "RECTSTART")
            std::cout << "ERROR rectangular board is not supported" << std::endl;

        else if (cmd == "RESTART")
        {
            bd.reset();
            std::cout << "OK" << std::endl;
        }

        else if (cmd == "TAKEBACK")
        {
            bd.undo_move();
            std::cout << "OK" << std::endl;
        }
#ifndef NDEBUG
        // Board test commands
        else if (cmd == "EXIT")
            break;

        else if (cmd == "RST")
        {
            bd.reset();
            std::cout << bd << std::endl;
        }

        else if (cmd == "D")
        {
            std::cin >> cmd;
            bd.do_move(cmd);
            std::cout << bd << std::endl;
        }

        else if (cmd == "U")
        {
            bd.undo_move();
            std::cout << bd << std::endl;
        }

        else if (cmd == "P")
            std::cout << bd << std::endl;
#endif
    }
}
