/*      _____                __    ______
 *     / ___ \              / /   /___  /
 *    / /__/ /___  ____  __/ /_______/ /    ____  ____
 *   / _____/ __ \/ __ \/_   _/ __  / /    / __ \/ __ \
 *  / /    /  ___/ / / / / /_/ /_/ / /____/  ___/ / / /
 * /_/     \____/_/ /_/ /___/\__,_/______/\____/_/ /_/
 *
 * PentaZen, a Gomoku/Renju playing engine developed by Sun Yuliang.
 */

#include <algorithm>
#include <iomanip>
#include <string>

#include "board.h"

// Change these files according to board size and game rule
#include "maintable_15f.h"
#include "maintable_15r.h"

NArray<int,   MOVE_CAPACITY,    DIRECTION_NB>  Board::indexOfTable;
NArray<int,   MOVE_CAPACITY,    DIRECTION_NB>  Board::indexOnTable;
NArray<Score, INTERVAL_TYPE_NB, 1024>          Board::ScoreTable;

namespace {

constexpr int D[4] = {
    1,                            // right
    (1 << BOARD_SIDE_BIT) - 1,    // down left
    (1 << BOARD_SIDE_BIT),        // down
    (1 << BOARD_SIDE_BIT) + 1,    // down right
};

constexpr int N2[16] = {
    -D[3] - D[3], -D[2] - D[2], -D[1] - D[1],
    -D[3]       , -D[2]       , -D[1]       ,
    -D[0] - D[0], -D[0] , D[0],  D[0] + D[0],
     D[1]       ,  D[2]       ,  D[3]       ,
     D[1] + D[1],  D[2] + D[2],  D[3] + D[3]
};

constexpr Score ScoreHelper[MATERIAL_NB][INTERVAL_TYPE_NB] = {
    { SCORE_NULL, SCORE_NULL },
    { SCORE_NULL, SCORE_NULL },
    { SCORE_NULL, SCORE_NULL },
    {   B4ScoreO,   B4ScoreI },
    {   F3ScoreO,   F3ScoreI },
    {   B3ScoreO,   B3ScoreI },
    {   F2ScoreO,   F2ScoreI },
    {   B2ScoreO,   B2ScoreI },
    {   F1ScoreO,   F1ScoreI },
    {   B1ScoreO,   B1ScoreI },
};

// Origin interval array is used for interval type check. This array is copied
// from the immediately reset interval.
NArray<Interval, PIECE_NB, VECTOR_SIZE, BOARD_SIDE> RawInterval;

// Helper functions
Move start_of(Move m, Direction d)
{
    while (is_ok(m - D[d]))
        m -= D[d];
    return m;
}

Move end_of(Move m, Direction d)
{
    while (is_ok(m + D[d]))
        m += D[d];
    return m;
}

int mdiag_of(Move m)
{
    Move s = start_of(m, D_MDIAG);
    int r = rank_of(s);
    return r == 0 ? file_of(s) : r + BOARD_SIDE - 1;
}

int adiag_of(Move m)
{
    Move s = start_of(m, D_ADIAG);
    int r = rank_of(s);
    return r == 0 ? file_of(s) : r + BOARD_SIDE - 1;
}

int mdiag_index_on(Move m)
{
    int ret = 0;
    while (is_ok(m - D[D_MDIAG]))
    {
        m -= D[D_MDIAG];
        ++ret;
    }
    return ret;
}

int adiag_index_on(Move m)
{
    int ret = 0;
    while (is_ok(m - D[D_ADIAG]))
    {
        m -= D[D_ADIAG];
        ++ret;
    }
    return ret;
}

int index_of_helper(Move m, Direction d)
{
    return d == D_RANK ? rank_of(m)
         : d == D_FILE ? file_of(m) + BOARD_SIDE
         : d == D_MDIAG ? mdiag_of(m) + BOARD_SIDE * 2
         : d == D_ADIAG ? adiag_of(m) + BOARD_SIDE * 4 - 1 : 0;
}

int index_on_helper(Move m, Direction d)
{
    return d == D_RANK ? file_of(m)
         : d == D_FILE ? rank_of(m)
         : d == D_MDIAG ? mdiag_index_on(m)
         : d == D_ADIAG ? adiag_index_on(m) : 0;
}

// Return the type of interval, either outer or inner
inline IntervalType type_of(const Interval &itv, Piece p, int vind, int sind)
{
    return itv.begin() == RawInterval[p][vind][sind].begin()
        || itv.end() == RawInterval[p][vind][sind].end() ? OUTER : INNER;
}

} // namespace

Board::Board()
{
    // Calculate index of and index on table. They must be generated at first
    // or some other tables will not be initialized correctly.
    for (auto m = Move(0); m != MOVE_CAPACITY; ++m)
        for (auto d = Direction(0); d != DIRECTION_NB; ++d)
            if (is_ok(m))
            {
                indexOfTable[m][d] = index_of_helper(m, d);
                indexOnTable[m][d] = index_on_helper(m, d);
            }

    // Calculate score table
    ScoreTable.fill(SCORE_NULL);
    for (auto i = 0; i != INTERVAL_TYPE_NB; ++i)
        for (UInt16 j = 0; j != 1024; ++j)
            for (auto m = Material(0); m != MATERIAL_NB; ++m)
                if (j & (1u << m))
                    ScoreTable[i][j] += ScoreHelper[m][i];

    // Initialize a rule
    rule = RENJU;
    
    // Reset the board
    reset();
}

void Board::init()
{
    reset();
}

// Return true if F3 is valid. This function is just a wrapper. More than one
// F3 on the interval is not considered.
inline bool Board::is_valid_F3(Piece p, Move m, Direction d, const Interval &itv)
{
    int iof = index_of(m, d);
    int ion = index_on(m, d);

    if (rule == RENJU && p == BLACK)
    {
        // Find a position to form one F4 without B4
        for (auto i = m + D[d] * (itv.begin() - ion); i != m + D[d] * (itv.end() - ion); i += D[d])
            if (   board[i] == EMPTY
                && query<US, INC>(p, i, {F4}) == 1
                && query<US, INC>(p, i, {B4}) == 0)
                return true;

        // If fails the check, clear the relevant see bits on the interval
        for (auto i = itv.begin(); i != itv.end(); ++i)
            see[p][iof][i] &= ~((1u << 2) | (1u << 25));

        return false;
    }
    return true;
}

template<>
void Board::line_update<INC>(Piece p, Move m, Direction d, const Interval &itv)
{
    int iof = index_of(m, d);
    int ion = index_on(m, d);

    // Reset related see array elements if interval length is smaller than 5
    if (itv.length() < 5)
    {
        for (auto i = itv.begin(); i != itv.end(); ++i)
            see[p][iof][i] = 0;
        return;
    }
    
    // Get main table entry pointer
    const UInt32 *ptr = (rule == FREESTYLE || (rule == RENJU && p == WHITE))
                        ? MainTable_f[query_vectorBoard(p, iof, itv) + (1 << itv.length()) - 1]
                        : MainTable_r[query_vectorBoard(p, iof, itv) + (1 << itv.length()) - 1];

    // The first element contains merged material info
    UInt32 ele = *ptr, mat;

    // The rest elements contain see info. Copy them to the related see array elements.
    for (auto i = itv.begin(); i != itv.end(); ++i)
        see[p][iof][i] = *++ptr;

    // Update materialInc and score
    while ((mat = (ele & 0xf)) != MATERIAL_NULL)
    {
        ele >>= 4;

        // Further check for F3
        if (mat == F3 && !is_valid_F3(p, m, d, itv))
            continue;

        ++materialInc[p][mat];
        score[pieceCnt][p] += ScoreHelper[mat][type_of(itv, p, iof, ion)];
    }
}

template<>
void Board::line_update<DEC>(Piece p, Move m, Direction d, const Interval &itv)
{
    int iof = index_of(m, d);
    int ion = index_on(m, d);

    // Nothing to do if interval length is smaller than 5
    if (itv.length() < 5)
        return;
    
    const int tmp = query_vectorBoard(p, iof, itv);

    // Nothing to do if there is no piece on the interval
    if (tmp == 0)
        return;
    
    // Get main table entry pointer
    const UInt32 *ptr = (rule == FREESTYLE || (rule == RENJU && p == WHITE))
                        ? MainTable_f[tmp + (1 << itv.length()) - 1]
                        : MainTable_r[tmp + (1 << itv.length()) - 1];

    // The first element contains merged material info
    UInt32 ele = *ptr, mat;

    // Update materialInc and score
    while ((mat = (ele & 0xf)) != MATERIAL_NULL)
    {
        ele >>= 4;

        // Further check for F3
        if (mat == F3 && !is_valid_F3(p, m, d, itv))
            continue;

        --materialInc[p][mat];
        score[pieceCnt][p] -= ScoreHelper[mat][type_of(itv, p, iof, ion)];
    }
}

void Board::update_material_see(Move m)
{
    int iof, ion;
    Interval tmpitv;

    // Clear materialInc, make material stack grow and initialize current score
    materialInc.fill(0);
    material[pieceCnt] = material[pieceCnt - 1];
    score[pieceCnt] = score[pieceCnt - 1];
    
    // Save related see array elements in see stack for restoring
    for (auto p = Piece(0); p != PIECE_NB; ++p)
        for (auto d = Direction(0); d != DIRECTION_NB; ++d)
            seeStack[pieceCnt - 1][p][d] = see[p][index_of(m, d)];

    // Substract old info on four directions
    for (auto p = Piece(0); p != PIECE_NB; ++p)
        for (auto d = Direction(0); d != DIRECTION_NB; ++d)
            line_update<DEC>(p, m, d, interval[p][index_of(m, d)][index_on(m, d)]);

    // Update vector board
    update_vectorBoard(m);

    // Add new info on four directions
    for (auto d = Direction(0); d != DIRECTION_NB; ++d)
    {
        iof = index_of(m, d);
        ion = index_on(m, d);

        line_update<INC>(sideToMove, m, d, interval[sideToMove][iof][ion]);

        tmpitv.init(interval[oppoToMove][iof][ion].begin(), ion);
        line_update<INC>(oppoToMove, m, d, tmpitv);

        tmpitv.init(ion + 1, interval[oppoToMove][iof][ion].end());
        line_update<INC>(oppoToMove, m, d, tmpitv);
    }

    // Update material from materialInc
    for (auto p = Piece(0); p != PIECE_NB; ++p)
        for (auto i = Material(0); i != MATERIAL_NB; ++i)
            material[pieceCnt][p][i] += materialInc[p][i];
}

void Board::restore_see(Move m)
{
    // Copy the backup in seeStack to the related see elements
    for (auto p = Piece(0); p != PIECE_NB; ++p)
        for (auto d = Direction(0); d != DIRECTION_NB; ++d)
            see[p][index_of(m, d)] = seeStack[pieceCnt][p][d];
}

void Board::update_interval(Move m)
{
    int iof, ion;

    for (auto d = Direction(0); d != DIRECTION_NB; ++d)
    {
        iof = index_of(m, d);
        ion = index_on(m, d);

        for (auto i = interval[oppoToMove][iof][ion].begin(); i != ion; ++i)
            interval[oppoToMove][iof][i].set_end(ion);

        for (auto i = ion + 1; i != interval[oppoToMove][iof][ion].end(); ++i)
            interval[oppoToMove][iof][i].set_begin(ion + 1);
    }
}

void Board::restore_interval(Move m)
{
    int iof, ion;

    for (auto d = Direction(0); d != DIRECTION_NB; ++d)
    {
        iof = index_of(m, d);
        ion = index_on(m, d);

        for (auto i = interval[oppoToMove][iof][ion].begin(); i != interval[oppoToMove][iof][ion].end(); ++i)
            interval[oppoToMove][iof][i] = interval[oppoToMove][iof][ion];
    }
}

void Board::update_movelist(Move m)
{
    mListStack[pieceCnt] = mListStack[pieceCnt - 1];
    mListStack[pieceCnt].remove(m);

    for (auto &i : N2)
        if (in_board(m + i))
            mListStack[pieceCnt].insert(m + i);
}

void Board::do_move(int r, int f)
{
    assert(0 <= r && r < BOARD_SIDE);
    assert(0 <= f && f < BOARD_SIDE);

    do_move(make_move(r, f));
}

void Board::do_move(const std::string &s)
{
    do_move(BOARD_SIDE - stoi(s.substr(1, s.size() - 1)), toupper(s[0]) - 'A');
}

void Board::do_move(Move m)
{
    assert(is_ok(m));
    assert(board[m] == EMPTY);
    assert(0 <= pieceCnt && pieceCnt < MOVE_SIZE);

    // The order of these function calls are extremely critical
    pieceList[pieceCnt++] = m;
    update_material_see(m);
    update_interval(m);
    update_movelist(m);
    board[m] = sideToMove;
    sideToMove = ~sideToMove;
    oppoToMove = ~oppoToMove;
}

void Board::undo_move()
{
    assert(0 < pieceCnt && pieceCnt <= MOVE_SIZE);

    sideToMove = ~sideToMove;
    oppoToMove = ~oppoToMove;
    Move m = pieceList[--pieceCnt];
    board[m] = EMPTY;
    restore_see(m);
    restore_vectorBoard(m);
    restore_interval(m);
}

// Return see value of the move
Score Board::see_of(Move m, double atk, double def) const
{
    int iof, ion;
    IntervalType itvtp_us, itvtp_opp;
    double inc = 0, dec = 0;

    for (auto d = Direction(0); d != DIRECTION_NB; ++d)
    {
        iof = index_of(m, d);
        ion = index_on(m, d);
        itvtp_us = type_of(interval[sideToMove][iof][ion], sideToMove, iof, ion);
        itvtp_opp = type_of(interval[~sideToMove][iof][ion], ~sideToMove, iof, ion);

        // The mask is 10-bit long and should ensure the three right most bits to be 0
        inc += ScoreTable[itvtp_us][(see[sideToMove][iof][ion]) & 1016u];
        inc -= ScoreTable[itvtp_us][(see[sideToMove][iof][ion] >> 7) & 1016u];
        dec -= ScoreTable[itvtp_opp][(see[~sideToMove][iof][ion] >> 14) & 1016u];
        dec += ScoreTable[itvtp_opp][(see[~sideToMove][iof][ion] >> 21) & 1016u];
    }

    return Score(inc * atk + dec * def);
}

// Reset the board to empty status. The order of is critical.
void Board::reset()
{
    // Reset member variables
    pieceCnt = 0;
    sideToMove = BLACK;
    oppoToMove = ~sideToMove;

    // Fill these arrays with zeros
    material.fill(0);
    score.fill(SCORE_NULL);
    see.fill(0);
    vectorBoard.fill(0);

    // Reset the initial move list
    mListStack[pieceCnt].reset();

    // Set board array according to the square type
    for (auto m = Move(0); m != MOVE_CAPACITY; ++m)
        board[m] = is_ok(m) ? EMPTY : PIECE_INVALID;

    // Initialize interval array
    for (auto p = Piece(0); p != PIECE_NB; ++p)
        for (auto m = Move(0); m != MOVE_CAPACITY; ++m)
            if (is_ok(m))
                for (auto d = Direction(0); d != DIRECTION_NB; ++d)
                {
                    interval[p][index_of(m, d)][index_on(m, d)].set_begin(0); 
                    interval[p][index_of(m, d)][index_on(m, d)].set_end(distance_between(start_of(m, d), end_of(m, d)) + 1);
                }
    
    // Copy to origin interval
    RawInterval = interval;
    
    // Initialize see array. This array must be initialized because it
    // is non-empty even though there is no piece on the board.
    for (auto p = Piece(0); p != PIECE_NB; ++p)
        for (auto d = Direction(0); d != DIRECTION_NB; ++d)
            for (Move m = Move(0); m != MOVE_CAPACITY; ++m)
                if (is_ok(m))
                    line_update<INC>(p, m, ~d, interval[p][index_of(m, ~d)][index_on(m, ~d)]);
}

// Print the board for test and debug.
std::ostream &operator<<(std::ostream &os, const Board &bd)
{
#if 1
    // Display Board
    for (auto r = 0; r != BOARD_SIDE; ++r)
    {
        for (auto f = 0; f != BOARD_SIDE; ++f)
        {
            Move m = make_move(r, f);

            if (bd.board[m] == BLACK)
                std::cout << "X";
            else if (bd.board[m] == WHITE)
                std::cout << "O";
            // else if (bd.mListStack[bd.pieceCnt].contains(m))
            //     std::cout << "*";
            else if (bd.query<US, INC>(BLACK, m, {}))
                std::cout << "*";
            else if (bd.board[m] == EMPTY)
                std::cout << ".";
            
            std::cout << " ";
        }
        std::cout << BOARD_SIDE - r << std::endl;
    }

    for (auto i = 0; i != BOARD_SIDE; ++i)
        std::cout << std::left << std::setw(2) << static_cast<char>('A' + i) << std::right;
#endif

#if 1
    // Display piece list
    std::cout << std::endl << bd.pieceCnt << (bd.pieceCnt < 2 ? " move " : " moves ");

    for (auto i = Move(0); i != bd.pieceCnt; ++i)
        std::cout << bd.pieceList[i] << " ";
#endif

#if 1
    // Display side to move
    std::cout << std::endl << "side to move " << bd.sideToMove;
#endif

#if 1
    // Display materials
    std::cout << std::endl << "      C6 C5 F4 B4 F3 B3 F2 B2 F1 B1";

    for (auto p = Piece(0); p != PIECE_NB; ++p)
    {
        std::cout << std::endl << p; 

        for (auto i = Material(0); i != MATERIAL_NB; ++i)
            std::cout << std::setw(3) << bd.query(p, i);

#if 0
        // Display scores
        std::cout << " (" << bd.score[bd.pieceCnt][p] << ")";
#endif
    }
#endif

    return os;
}
