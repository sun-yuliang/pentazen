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
#include <string>

#include "protocol.h"

namespace {

void to_upper(std::string &str)
{
    for (auto &c : str)
        c = toupper(c);
}

} // namespace

// Main loop.
void loop(Board &bd)
{
    std::string cmd;
    int r, f;

    while (true)
    {
        std::cin >> cmd;
        to_upper(cmd);

        if (cmd == "D")
        {
            std::cin >> f >> r;
            bd.do_move(r, f);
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
