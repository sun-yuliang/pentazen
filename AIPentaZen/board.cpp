/*      _____                __    ______
 *     / ___ \              / /   /___  /
 *    / /__/ /___  ____  __/ /_______/ /    ____  ____
 *   / _____/ __ \/ __ \/_   _/ __  / /    / __ \/ __ \
 *  / /    /  ___/ / / / / /_/ /_/ / /____/  ___/ / / /
 * /_/     \____/_/ /_/ /___/\__,_/______/\____/_/ /_/
 *
 * PentaZen, a Gomoku/Renju playing engine developed by Sun Yuliang.
 */

#include <iomanip>

#include "board.h"

Board::Board()
{
    reset();
}

void Board::reset()
{
    pieceCnt = 0;
    sideToMove = BLACK;

    for (auto i = 0; i != BOARD_CAPACITY; ++i)
        board[i] = in_board(i) ? EMPTY : PIECE_INVALID;
}

void Board::do_move(const Move m)
{
    assert(in_board(m));

    pieceList[pieceCnt++] = m;
    board[m] = sideToMove;
    sideToMove = ~sideToMove;
}

void Board::do_move(const int r, const int f)
{
    do_move(make_move(r, f));
}

void Board::undo_move()
{
    if (pieceCnt > 0)
    {
        board[pieceList[--pieceCnt]] = EMPTY;
        sideToMove = ~sideToMove;
    }
}

std::ostream &operator<<(std::ostream &os, const Board &bd)
{
    Move m;

    for (auto r = 0; r != BOARD_SIDE; ++r)
    {
        std::cout << std::setw(2) << r;
        for (auto f = 0; f != BOARD_SIDE; ++f)
        {
            m = make_move(r, f);

            if (bd.board[m] == BLACK)
                std::cout << "   X";
            else if (bd.board[m] == WHITE)
                std::cout << "   O";
            else if (bd.board[m] == EMPTY)
                std::cout << "   .";
        }
        std::cout << std::endl << std::endl;
    }

    std::cout << "  ";
    for (auto i = 0; i != BOARD_SIDE; ++i)
        std::cout << std::setw(4) << i;
    
    return os;
}
