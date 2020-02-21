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

    for (Move i = MOVE_NULL; i != BOARD_CAPACITY; ++i)
        board[i] = is_ok(i) ? EMPTY : PIECE_INVALID;
}

template<Direction d> Move Board::start_point_of(Move m) const
{
    assert(is_ok(m));
    while (in_board(m - D[d]))
        m -= D[d];
    return m;
}

template<Direction d> Move Board::end_point_of(Move m) const
{
    assert(is_ok(m));
    while (in_board(m + D[d]))
        m += D[d];
    return m;
}

int Board::mdiag_of(Move m) const
{
    assert(is_ok(m));
    Move s = start_point_of<D_MDIAG>(m);
    int r = rank_of(s);
    return r == 0 ? file_of(s) : r + BOARD_SIDE_CAPACITY - 1;
}

int Board::adiag_of(Move m) const
{
    assert(is_ok(m));
    Move s = start_point_of<D_ADIAG>(m);
    int r = rank_of(s);
    return r == 0 ? file_of(s) : r + BOARD_SIDE_CAPACITY - 1;
}

void Board::update_interval(Move m)
{
    assert(is_ok(m));
    Piece c = sideToMove - 1;

    for (auto i = 0; i != DIRECTION_NB; ++i)
    {
        for (auto j = interval[c][i][m].begin; j <= m - D[i]; j += D[i])
            interval[c][i][j].end = m - D[i];

        for (auto j = m + D[i]; j <= interval[c][i][m].end; j += D[i])
            interval[c][i][j].begin = m + D[i];
    }
}

void Board::restore_interval(Move m)
{
    assert(is_ok(m));
    Piece c = ~sideToMove - 1;

    for (auto i = 0; i != DIRECTION_NB; ++i)
    {
        for (Move j = interval[c][i][m].begin; j <= interval[c][i][m].end; j += D[i])
        {
            interval[c][i][j].begin = interval[c][i][m].begin;
            interval[c][i][j].end = interval[c][i][m].end;
        }
    }
}

void Board::do_move(Move m)
{
    assert(is_ok(m));

    pieceList[pieceCnt++] = m;
    board[m] = sideToMove;
    sideToMove = ~sideToMove;
}

void Board::do_move(int r, int f)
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
