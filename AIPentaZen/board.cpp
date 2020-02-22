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

namespace {

int VectorIndexTable[BOARD_CAPACITY][DIRECTION_NB];
int DirectionIndexTable[BOARD_CAPACITY][DIRECTION_NB];

} // namespace

Board::Board()
{
    init();

    // Generate helper tables
    for (auto i = Move(0); i != BOARD_CAPACITY; ++i)
        for (auto d = Direction(0); d != DIRECTION_NB; ++d)
            if (is_ok(i))
                VectorIndexTable[i][d] = index_of_helper(i, d);
    
    for (auto i = Move(0); i != BOARD_CAPACITY; ++i)
        for (auto d = Direction(0); d != DIRECTION_NB; ++d)
            if (is_ok(i))
                DirectionIndexTable[i][d] = d == D_RANK ? file_of(i)
                                          : d == D_FILE ? rank_of(i)
                                          : d == D_MDIAG ? mdiag_index_of(i)
                                          : d == D_ADIAG ? adiag_index_of(i) : 0;
}

void Board::init()
{
    reset();
}

void Board::reset()
{
    pieceCnt = 0;
    sideToMove = BLACK;

    // reset board
    for (auto i = Move(0); i != BOARD_CAPACITY; ++i)
        board[i] = is_ok(i) ? EMPTY : PIECE_INVALID;

    // reset interval
    for (auto c = 0; c != COLOR_NB; ++c)
        for (auto d = Direction(0); d != DIRECTION_NB; ++d)
            for (auto i = Move(0); i != BOARD_CAPACITY; ++i)
                if (in_board(i))
                {
                    interval[c][d][i].start = 0; 
                    interval[c][d][i].end = distance_between(start_of(i, d), end_of(i, d));
                }
}

Move Board::start_of(Move m, Direction d) const
{
    assert(is_ok(m));

    while (in_board(m - D[d]))
        m -= D[d];
    return m;
}

Move Board::end_of(Move m, Direction d) const
{
    assert(is_ok(m));
    
    while (in_board(m + D[d]))
        m += D[d];
    return m;
}

int Board::mdiag_of(Move m) const
{
    assert(is_ok(m));

    Move s = start_of(m, D_MDIAG);
    int r = rank_of(s);
    return r == 0 ? file_of(s) : r + BOARD_SIDE - 1;
}

int Board::adiag_of(Move m) const
{
    assert(is_ok(m));

    Move s = start_of(m, D_ADIAG);
    int r = rank_of(s);
    return r == 0 ? file_of(s) : r + BOARD_SIDE - 1;
}

int Board::mdiag_index_of(Move m) const
{
    assert(is_ok(m));

    int ret = 0;
    while (in_board(m - D[D_MDIAG]))
    {
        m -= D[D_MDIAG];
        ++ret;
    }
    return ret;
}

int Board::adiag_index_of(Move m) const
{
    assert(is_ok(m));

    int ret = 0;
    while (in_board(m - D[D_ADIAG]))
    {
        m -= D[D_ADIAG];
        ++ret;
    }
    return ret;
}

int Board::index_of_helper(Move m, Direction d) const
{
    assert(is_ok(m));

    return d == D_RANK ? rank_of(m)
         : d == D_FILE ? file_of(m) + BOARD_SIDE
         : d == D_MDIAG ? mdiag_of(m) + BOARD_SIDE * 2
         : d == D_ADIAG ? adiag_of(m) + BOARD_SIDE * 4 - 1 : 0;
}

void Board::update_interval(Move m)
{
    assert(is_ok(m));

    Piece c = sideToMove - 1;

    for (auto d = 0; d != DIRECTION_NB; ++d)
    {
        for (auto i = interval[c][d][m].start; i <= m - D[d]; i += D[d])
            interval[c][d][i].end = m - D[d];

        for (auto i = m + D[d]; i <= interval[c][d][m].end; i += D[d])
            interval[c][d][i].start = m + D[d];
    }
}

void Board::restore_interval(Move m)
{
    assert(is_ok(m));

    Piece c = ~sideToMove - 1;

    for (auto d = 0; d != DIRECTION_NB; ++d)
    {
        for (auto i = interval[c][d][m].start; i <= interval[c][d][m].end; i += D[d])
        {
            interval[c][d][i].start = interval[c][d][m].start;
            interval[c][d][i].end = interval[c][d][m].end;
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
