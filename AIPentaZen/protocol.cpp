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

#ifndef NDEBUG
        if (cmd == "RESET")
            bd.init();

        else if (cmd == "DISPLAYALL")
        {
            Board::DisplayBoard = true;
            Board::DisplayPieceList = true;
            Board::DisplaySideToMove = true;
            Board::DisplayMaterial = true;
        }

        else if (cmd == "TARGETPIECE")
        {
            std::cin >> tmp;
            Board::TargetPiece = Piece(stoi(tmp));
        }

        else if (cmd == "TARGETMM")
        {
            std::cin >> tmp;
            Board::TargetMM = MaterialMask(stoi(tmp));
        }

        else if (cmd == "D")
        {
            std::cin >> tmp;
            bd.do_move(tmp);
        }

        else if (cmd == "DP")
        {
            std::cin >> tmp;
            bd.do_move(tmp);
            std::cout << bd << std::endl;
        }

        else if (cmd == "U")
            bd.undo_move();
        
        else if (cmd == "UP")
        {
            bd.undo_move();
            std::cout << bd << std::endl;
        }

        else if (cmd == "P")
            std::cout << bd << std::endl;
        
        else if (cmd == "EXIT")
            break;
#endif
    }
}
