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
#include <memory.h>
#include <string>

#include "board.h"
#include "maintable_15r.h"

int Board::indexOfTable[MOVE_CAPACITY][DIRECTION_NB];
int Board::indexOnTable[MOVE_CAPACITY][DIRECTION_NB];

bool Board::DisplayBoard;
bool Board::DisplayPieceList;
bool Board::DisplaySideToMove;
bool Board::DisplayMaterial;
Piece Board::TargetPiece;
MaterialMask Board::TargetMM;

Board::Board()
{
    // Generate essential helper tables. These tables must be generated
    // at first or the other tables will not be initialized correctly.
    for (auto m = Move(0); m != MOVE_CAPACITY; ++m)
        for (auto d = Direction(0); d != DIRECTION_NB; ++d)
            if (is_ok(m))
            {
                indexOfTable[m][d] = index_of_helper(m, d);
                indexOnTable[m][d] = index_on_helper(m, d);
            }
    
    // Reset the board
    reset();

    // Disable all display options
    DisplayBoard = false;
    DisplayPieceList = false;
    DisplaySideToMove = false;
    DisplayMaterial = false;
    TargetPiece = BLACK;
    TargetMM = MATERIAL_MASK_NULL;
}

void Board::init()
{
    reset();
}

Move Board::start_of(Move m, Direction d) const
{
    assert(is_ok(m));

    while (is_ok(m - D[d]))
        m -= D[d];
    return m;
}

Move Board::end_of(Move m, Direction d) const
{
    assert(is_ok(m));

    while (is_ok(m + D[d]))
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

int Board::mdiag_index_on(Move m) const
{
    assert(is_ok(m));

    int ret = 0;
    while (is_ok(m - D[D_MDIAG]))
    {
        m -= D[D_MDIAG];
        ++ret;
    }
    return ret;
}

int Board::adiag_index_on(Move m) const
{
    assert(is_ok(m));

    int ret = 0;
    while (is_ok(m - D[D_ADIAG]))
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

int Board::index_on_helper(Move m, Direction d) const
{
    assert(is_ok(m));

    return d == D_RANK ? file_of(m)
         : d == D_FILE ? rank_of(m)
         : d == D_MDIAG ? mdiag_index_on(m)
         : d == D_ADIAG ? adiag_index_on(m) : 0;
}

void Board::update_interval(Move m)
{
    int iof, ion;

    for (auto d = Direction(0); d != DIRECTION_NB; ++d)
    {
        iof = index_of(m, d);
        ion = index_on(m, d);

        for (auto i = interval[oppoToMove][iof][ion].start; i <= ion - 1; ++i)
            interval[oppoToMove][iof][i].end = ion - 1;

        for (auto i = ion + 1; i <= interval[oppoToMove][iof][ion].end; ++i)
            interval[oppoToMove][iof][i].start = ion + 1;
    }
}

void Board::restore_interval(Move m)
{
    int iof, ion;

    for (auto d = Direction(0); d != DIRECTION_NB; ++d)
    {
        iof = index_of(m, d);
        ion = index_on(m, d);

        for (auto i = interval[oppoToMove][iof][ion].start; i <= interval[oppoToMove][iof][ion].end; ++i)
            interval[oppoToMove][iof][i] = interval[oppoToMove][iof][ion];
    }
}

template<> void Board::line_update<INC>(Piece p, int vind, Interval &itv)
{
    int len = itv.length();

    if (len < 5)
    {
        for (auto i = 0; i != len; ++i)
            see[p][vind][i + itv.start] = MATERIAL_MASK_NULL;
        return;
    }
    
    int tmp = query_vectorBoard(p, vind, itv);
    int mind = tmp + (1 << len) - 1;
    
    if (tmp != 0)
    {
        for (auto i = 0; i != MATERIAL_CAPACITY; ++i)
        {
            if (MainTable[mind][i] == MATERIAL_NULL)
                break;
            else
                ++materialInc[p][MainTable[mind][i]];
        }
    }

    for (auto i = 0; i != len; ++i)
        see[p][vind][i + itv.start] = MainTable[mind][i + MATERIAL_CAPACITY];
}

template<> void Board::line_update<DEC>(Piece p, int vind, Interval &itv)
{
    int len = itv.length();

    if (len < 5)
        return;
    
    int tmp = query_vectorBoard(p, vind, itv);
    int mind = tmp + (1 << len) - 1;
    
    if (tmp != 0)
    {
        for (auto i = 0; i != MATERIAL_CAPACITY; ++i)
        {
            if (MainTable[mind][i] == MATERIAL_NULL)
                break;
            else
                --materialInc[p][MainTable[mind][i]];
        }
    }
}

void Board::update_material_see(Move m)
{
    Interval tmp;
    int iof, ion;

    memset(materialInc, 0, sizeof(materialInc));
    memcpy(material[pieceCnt], material[pieceCnt - 1], sizeof(material[pieceCnt]));
    
    for (auto p = Piece(0); p != PIECE_NB; ++p)
        for (auto d = Direction(0); d != DIRECTION_NB; ++d)
            memcpy(seeStack[pieceCnt - 1][p][d], see[p][index_of(m, d)], sizeof(see[p][index_of(m, d)]));

    for (auto p = Piece(0); p != PIECE_NB; ++p)
        for (auto d = Direction(0); d != DIRECTION_NB; ++d)
        {
            iof = index_of(m, d);
            ion = index_on(m, d);
            line_update<DEC>(p, iof, interval[p][iof][ion]);
        }

    update_vectorBoard(m);

    for (auto d = Direction(0); d != DIRECTION_NB; ++d)
    {
        iof = index_of(m, d);
        ion = index_on(m, d);

        line_update<INC>(sideToMove, iof, interval[sideToMove][iof][ion]);

        tmp.init(interval[oppoToMove][iof][ion].start, ion - 1);
        line_update<INC>(oppoToMove, iof, tmp);

        tmp.init(ion + 1, interval[oppoToMove][iof][ion].end);
        line_update<INC>(oppoToMove, iof, tmp);
    }

    for (auto p = Piece(0); p != PIECE_NB; ++p)
        for (auto i = Material(0); i != MATERIAL_NB; ++i)
            material[pieceCnt][p][i] += materialInc[p][i];
}

void Board::restore_see(Move m)
{
    for (auto p = Piece(0); p != PIECE_NB; ++p)
        for (auto d = Direction(0); d != DIRECTION_NB; ++d)
            memcpy(see[p][index_of(m, d)], seeStack[pieceCnt][p][d], sizeof(see[p][index_of(m, d)]));
}

void Board::do_move(int r, int f)
{
    assert(0 <= r && r < BOARD_SIDE);
    assert(0 <= f && f < BOARD_SIDE);

    do_move(make_move(r, f));
}

void Board::do_move(std::string s)
{
    do_move(BOARD_SIDE - stoi(s.substr(1, s.size() - 1)), toupper(s[0]) - 'A');
}

void Board::do_move(Move m)
{
    assert(is_ok(m));
    assert(board[m] == EMPTY);
    assert(0 <= pieceCnt && pieceCnt < MOVE_SIZE);

    pieceList[pieceCnt++] = m;
    board[m] = sideToMove;
    update_material_see(m);
    update_interval(m);
    sideToMove = ~sideToMove;
    oppoToMove = ~oppoToMove;
}

void Board::undo_move()
{
    assert(0 < pieceCnt && pieceCnt <= MOVE_SIZE);

    Move m = pieceList[--pieceCnt];
    sideToMove = ~sideToMove;
    oppoToMove = ~oppoToMove;
    board[m] = EMPTY;
    restore_interval(m);
    restore_see(m);
}

// Reset the board to empty status. The order of initializing board
// members is important.
void Board::reset()
{
    // Reset variables
    pieceCnt = 0;
    sideToMove = BLACK;
    oppoToMove = ~sideToMove;

    // Fill these arrays with zeros
    memset(material, 0, sizeof(material));
    memset(vectorBoard, 0, sizeof(vectorBoard));
    memset(see, 0, sizeof(see));

    // Set board array according to the square type
    for (auto m = Move(0); m != MOVE_CAPACITY; ++m)
        board[m] = is_ok(m) ? EMPTY : PIECE_INVALID;

    // Initialize interval array
    for (auto p = Piece(0); p != PIECE_NB; ++p)
        for (auto m = Move(0); m != MOVE_CAPACITY; ++m)
            if (is_ok(m))
                for (auto d = Direction(0); d != DIRECTION_NB; ++d)
                {
                    interval[p][index_of(m, d)][index_on(m, d)].start = 0; 
                    interval[p][index_of(m, d)][index_on(m, d)].end = distance_between(start_of(m, d), end_of(m, d));
                }
    
    // Initialize see array. This array must be initialized because it
    // should not be empty even though there is no piece on the board.
    for (auto p = Piece(0); p != PIECE_NB; ++p)
        for (auto d = Direction(0); d != DIRECTION_NB; ++d)
            for (Move m = Move(0); m != MOVE_CAPACITY; ++m)
                if (is_ok(m))
                    line_update<INC>(p, index_of(m, ~d), interval[p][index_of(m, ~d)][index_on(m, ~d)]);
}

std::ostream &operator<<(std::ostream &os, const Board &bd)
{
    Move m;

    if (Board::DisplayBoard)
    {
        for (auto r = 0; r != BOARD_SIDE; ++r)
        {
            for (auto f = 0; f != BOARD_SIDE; ++f)
            {
                m = make_move(r, f);

                if (bd.board[m] == BLACK)
                    std::cout << "X";
                else if (bd.board[m] == WHITE)
                    std::cout << "O";
                else if (bd.query(Board::TargetPiece, m, Board::TargetMM))
                    std::cout << "*";
                    // std::cout << bd.query(Board::TargetPiece, m, Board::TargetMM);
                else if (bd.board[m] == EMPTY)
                    std::cout << ".";
                
                std::cout << " ";
            }
            std::cout << BOARD_SIDE - r << std::endl;
        }

        for (auto i = 0; i != BOARD_SIDE; ++i)
            std::cout << std::left << std::setw(2) << static_cast<char>('A' + i) << std::right;
    }

    if (Board::DisplayPieceList)
    {
        std::cout << std::endl << bd.pieceCnt << (bd.pieceCnt < 2 ? " move " : " moves ");
        for (auto i = Move(0); i != bd.pieceCnt; ++i)
            std::cout << bd.pieceList[i];
    }

    if (Board::DisplaySideToMove)
        std::cout << std::endl << "side to move " << bd.sideToMove;

    if (Board::DisplayMaterial)
    {
        std::cout << std::endl << "      C6 C5 F4 B4 F3 B3 F2 B2 F1 B1";
        for (auto p = Piece(0); p != PIECE_NB; ++p)
        {
            std::cout << std::endl << p; 
            for (auto i = Material(0); i != MATERIAL_NB; ++i)
                std::cout << std::setw(3) << bd.query(p, i);
        }
    }

    return os;
}
