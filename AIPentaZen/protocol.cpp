/*      _____                __    ______
 *     / ___ \              / /   /___  /
 *    / /__/ /___  ____  __/ /_______/ /    ____  ____
 *   / _____/ __ \/ __ \/_   _/ __  / /    / __ \/ __ \
 *  / /    /  ___/ / / / / /_/ /_/ / /____/  ___/ / / /
 * /_/     \____/_/ /_/ /___/\__,_/______/\____/_/ /_/
 *
 * PentaZen, a Gomoku/Renju playing engine developed by Sun Yuliang.
 */

#include <iostream>

#include "protocol.h"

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

        if (cmd == "RESET")
        {
            bd.init();
            std::cout << bd << std::endl;
        }

        if (cmd == "D")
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
        
        else if (cmd == "EXIT")
            break;
    }
}
