/*      _____                __    ______
 *     / ___ \              / /   /___  /
 *    / /__/ /___  ____  __/ /_______/ /    ____  ____
 *   / _____/ __ \/ __ \/_   _/ __  / /    / __ \/ __ \
 *  / /    /  ___/ / / / / /_/ /_/ / /____/  ___/ / / /
 * /_/     \____/_/ /_/ /___/\__,_/______/\____/_/ /_/
 *
 * PentaZen, a Gomoku/Renju playing engine developed by Sun Yuliang.
 */

#include <cstring>

#include "board.h"

void Board::reset()
{
    std::memset(board, 0, sizeof(board));
    gamePly = 0;
    sideToMove = BLACK;
}

void Board::do_move(const Move m)
{
    board[m] = sideToMove;
    sideToMove = ~sideToMove;
}
