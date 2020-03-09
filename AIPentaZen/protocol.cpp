/*      _____                __    ______
 *     / ___ \              / /   /___  /
 *    / /__/ /___  ____  __/ /_______/ /    ____  ____
 *   / _____/ __ \/ __ \/_   _/ __  / /    / __ \/ __ \
 *  / /    /  ___/ / / / / /_/ /_/ / /____/  ___/ / / /
 * /_/     \____/_/ /_/ /___/\__,_/______/\____/_/ /_/
 *
 * PentaZen, a Gomoku/Renju playing engine developed by Sun Yuliang.
 */

#include "protocol.h"

#ifndef NDEBUG
#include "movelist.h"
#endif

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
    std::string cmd, tmp;

    while (true)
    {
        std::cin >> cmd;
        to_upper(cmd);

#ifndef NDEBUG
        // Board test
        if (cmd == "EXIT")
            break;
            
        else if (cmd == "RST")
        {
            bd.init();
            std::cout << bd << std::endl;
        }

        else if (cmd == "D")
        {
            std::cin >> tmp;
            bd.do_move(tmp);
            std::cout << bd << std::endl;
        }

        else if (cmd == "U")
        {
            bd.undo_move();
            std::cout << bd << std::endl;
        }

        else if (cmd == "P")
            std::cout << bd << std::endl;

        // Move list test
        else if (cmd == "MOVELISTTEST")
        {
            MoveList<ExtMove> ml;

            while (true)
            {
                std::cin >> cmd;
                to_upper(cmd);

                if (cmd == "EXIT")
                    break;
                
                else if (cmd == "RST")
                {
                    ml.reset();
                    std::cout << cmd << std::endl << ml << std::endl;
                }

                else if (cmd == "I")
                {
                    int m;
                    std::cin >> m;
                    ml.insert(Move(m));
                    std::cout << cmd << " " << m << std::endl << ml << std::endl;
                }

                else if (cmd == "R")
                {
                    int m;
                    std::cin >> m;
                    ml.remove(Move(m));
                    std::cout << cmd << " " << m << std::endl << ml << std::endl;
                }
            }
        }
#endif
    }
}
