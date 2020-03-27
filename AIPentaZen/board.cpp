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
#include <string>

#include "board.h"
#include "tt.h"

#ifndef NDEBUG
#include "movegen.h"
#endif

// #include "maintable_20f.h"
#include "maintable_15f.h"
#include "maintable_15r.h"

extern TranspositionTable TT;

NArray<int,   MOVE_CAPACITY,    DIRECTION_NB>  Board::indexOfTable;
NArray<int,   MOVE_CAPACITY,    DIRECTION_NB>  Board::indexOnTable;
NArray<Score, 16384>                           Board::scoreTable;
NArray<Score, 16384>                           Board::seeTable;

namespace {

UInt64 Zobrist[PIECE_NB][MOVE_CAPACITY];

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

constexpr Score ScoreHelper[MATERIAL_NB] = {
    SCORE_ZERO, SCORE_ZERO, SCORE_ZERO, B4Score, F3Score, 
    B3Score, F2Score, B2Score, F1Score, B1Score,
};

constexpr Score SeeHelper[MATERIAL_NB] = {
    SCORE_ZERO, SCORE_ZERO, SCORE_ZERO, B4SeeScore, F3SeeScore, 
    B3SeeScore, F2SeeScore, B2SeeScore, F1SeeScore, B1SeeScore,
};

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

} // namespace

// F3 pack update function
template <Rule r> void F3Pack::update(const Board &bd)
{
    int ind1 = 0, ind2 = 0;

    memset(F4a, 0, sizeof(F4a));
    memset(F3d, 0, sizeof(F3d));

    for (auto m = move - D[direction] * 4; m <= move + D[direction] * 4; m += D[direction])
        if (bd.is_empty(m))
        {
            if (   ind1 < F3Pack::F4a_SIZE
                && bd.query<US, INC>(piece, m, F4) > 0)
                F4a[ind1++] = m;

            if (   ind2 < F3Pack::F3d_SIZE
                && bd.query<OPP, DEC>(~piece, m, F3) > 0)
                F3d[ind2++] = m;
        }
}

// F3 pack update function for black in renju rule
template <> void F3Pack::update<RENJU>(const Board &bd)
{
    int ind1 = 0, ind2 = 0;

    memset(F4a, 0, sizeof(F4a));
    memset(F3d, 0, sizeof(F3d));

    for (auto m = move - D[direction] * 4; m <= move + D[direction] * 4; m += D[direction])
        if (bd.is_empty(m))
        {
            if (   ind1 < F3Pack::F4a_SIZE 
                && bd.query<US, INC>(piece, m, F4) == 1
                && bd.query<US, INC>(piece, m, B4) == 0
                && bd.query<US, INC>(piece, m, F3) <= 1)
                F4a[ind1++] = m;

            if (   ind2 < F3Pack::F3d_SIZE
                && bd.query<OPP, DEC>(~piece, m, F3))
                F3d[ind2++] = m;
        }
}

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
    scoreTable.fill(SCORE_ZERO);
    for (UInt16 i = 0; i != 16384; ++i)
    {
        for (auto m = B4; m <= B1; ++m)
            if (i & (1u << (m - 3)))
                scoreTable[i] += ScoreHelper[m];

        for (auto m = B4; m <= B1; ++m)
            if (i & (1u << (m + 4)))
                scoreTable[i] -= ScoreHelper[m];
    }

    // Calculate see table
    seeTable.fill(SCORE_ZERO);
    for (UInt16 i = 0; i != 16384; ++i)
    {
        for (auto m = B4; m <= B1; ++m)
            if (i & (1u << (m - 3)))
                seeTable[i] += SeeHelper[m];

        for (auto m = B4; m <= B1; ++m)
        {
            // Neglect B4d and F3d score because we do not use see value to
            // generate or pick those moves
            if (m == B4 || m == F3)
                continue;

            if (i & (1u << (m + 4)))
                seeTable[i] -= SeeHelper[m];
        }
    }

    // Generate Zobrist table
    PRNG rng(1070372);
    for (auto i = 0; i != PIECE_NB; ++i)
        for (auto j = 0; j != MOVE_CAPACITY; ++j)
            Zobrist[i][j] = rng.rand<UInt64>();

    // Initialize a rule. Renju rule is good for test.
    rule = RENJU;
    
    // Reset the board
    reset();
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

    F3Pack pack(p, m, d, iof);
    bool formF3 = false;
    int ind1 = 0, ind2 = 0;

    // The first element contains merged material info
    UInt32 ele = *ptr++, mat;

    // Update materialInc and score
    while ((mat = (ele & 0xf)) != MATERIAL_NONE)
    {
        ele >>= 4;
        ++materialInc[p][mat];
        score[pieceCnt][p] += ScoreHelper[mat];

        if (mat == F3)
            formF3 = true;
    }

    // The rest elements contain see info. Copy them to the relevant see array
    // elements. If new F3 is formed and does not exist in F3 stack yet, insert
    // relevant moves into pack.
    if (formF3 && std::find(F3Stack[pieceCnt].begin(), F3Stack[pieceCnt].end(), pack) == F3Stack[pieceCnt].end())
    {
        for (auto i = itv.begin(); i != itv.end(); ++i)
        {
            if ((*ptr & (1u << 2)) && ind1 < F3Pack::F4a_SIZE)
                pack.F4a[ind1++] = m + D[d] * (i - ion);

            if ((*ptr & (1u << 25)) && ind2 < F3Pack::F3d_SIZE)
                pack.F3d[ind2++] = m + D[d] * (i - ion);
            
            // Save B4d move
            if (*ptr & (1u << 24))
                B4dStack[pieceCnt] = m + D[d] * (i - ion);

            see[p][iof][i] = *ptr++;
        }

        // Insert pack
        F3Stack[pieceCnt].emplace_back(pack);
    }

    // No F3 forms, copy only
    else
        for (auto i = itv.begin(); i != itv.end(); ++i)
        {
            // Save B4d move
            if (*ptr & (1u << 24))
                B4dStack[pieceCnt] = m + D[d] * (i - ion);

            see[p][iof][i] = *ptr++;
        }
}

template<>
void Board::line_update<DEC>(Piece p, Move m, Direction d, const Interval &itv)
{
    // Nothing to do if interval length is smaller than 5
    if (itv.length() < 5)
        return;
    
    const int tmp = query_vectorBoard(p, index_of(m, d), itv);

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
    while ((mat = (ele & 0xf)) != MATERIAL_NONE)
    {
        ele >>= 4;
        --materialInc[p][mat];
        score[pieceCnt][p] -= ScoreHelper[mat];
    }
}

void Board::F3Packs_update()
{
    Int16 F3cnt[PIECE_NB] = { 0, 0 };
    auto it = F3Stack[pieceCnt].begin();

    while (it != F3Stack[pieceCnt].end())
    {
        // Update each F3 pack
        rule == RENJU && it->piece == BLACK ? it->update<RENJU>(*this)
                                            : it->update<FREESTYLE>(*this);
        // Erase if not valid after update
        if (!it->valid(*this))
            it = F3Stack[pieceCnt].erase(it);
        else
            ++F3cnt[it++->piece];
    }

    // Re-update F3 in material
    for (auto p = Piece(0); p != PIECE_NB; ++p)
        material[pieceCnt][p][F3] = F3cnt[p];

    // Re-update F3 in materialInc
    for (auto p = Piece(0); p != PIECE_NB; ++p)
        materialInc[p][F3] = material[pieceCnt][p][F3] - material[pieceCnt - 1][p][F3];
}

void Board::update_material_see(Move m)
{
    // Clear materialInc, make material, score, F3 and B4d stack grow
    materialInc.fill(0);
    material[pieceCnt] = material[pieceCnt - 1];
    score[pieceCnt] = score[pieceCnt - 1];
    F3Stack[pieceCnt] = F3Stack[pieceCnt - 1];
    B4dStack[pieceCnt] = B4dStack[pieceCnt - 1];
    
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

    int iof, ion;
    Interval tmpitv;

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

    // Add materialInc to material
    for (auto p = Piece(0); p != PIECE_NB; ++p)
        for (auto i = Material(0); i != MATERIAL_NB; ++i)
            material[pieceCnt][p][i] += materialInc[p][i];

    // Update F3 packs
    F3Packs_update();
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
        if (is_empty(m + i))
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
    assert(is_empty(m));
    assert(0 <= pieceCnt && pieceCnt < MOVE_SIZE);

    // The order of the following function calls are critical
    board[m] = sideToMove;
    pieceList[pieceCnt++] = m;
    update_material_see(m);
    update_interval(m);
    update_movelist(m);
    key ^= Zobrist[sideToMove][m];
    sideToMove = ~sideToMove;
    oppoToMove = ~oppoToMove;
}

void Board::do_null_move()
{
    assert(!contains_null_move());

    sideToMove = ~sideToMove;
    oppoToMove = ~oppoToMove;
    nullMoveIndex = pieceCnt;
}

void Board::undo_move()
{
    assert(0 < pieceCnt && pieceCnt <= MOVE_SIZE);

    // The order of the following function calls are critical
    sideToMove = ~sideToMove;
    oppoToMove = ~oppoToMove;
    Move m = pieceList[--pieceCnt];
    board[m] = EMPTY;
    restore_see(m);
    restore_vectorBoard(m);
    restore_interval(m);
    materialInc.fill(0);
    key ^= Zobrist[sideToMove][m];
}

void Board::undo_null_move()
{
    assert(contains_null_move());

    sideToMove = ~sideToMove;
    oppoToMove = ~oppoToMove;
    nullMoveIndex = -1;
}

// Return the winning/losing/drawing piece if the game is already over. Else
// return PIECE_NONE.
Piece Board::check_wld_already() const
{
    if (query(BLACK, C5) > 0)
        return BLACK;

    if (query(WHITE, C5) > 0)
        return WHITE;

    if (pieceCnt >= MOVE_SIZE)
        return PIECE_DRAW;

    if (   (rule == RENJU)
        && (query(BLACK, C6) > 0
        ||  query_inc(BLACK, F4) + query_inc(BLACK, B4) >= 2
        ||  query_inc(BLACK, F3) >= 2))
        return WHITE;

    return PIECE_NONE;
}

// Return the winning/losing/drawing piece or PIECE_NONE by quiescence check.
// Move is the wld move and offset is the remaining move number to wld.
Piece Board::check_wld(int &offset) const
{
    Piece p = check_wld_already();

    if (p != PIECE_NONE)
    {
        offset = 0;
        return p;
    }

    // side to move has F4 or B4
    if (query(sideToMove, F4) > 0 || query(sideToMove, B4) > 0)
    {
        offset = 1;
        return sideToMove;
    }

    // oppo to move has F4 or several B4
    if (query(oppoToMove, F4) > 0 || query(oppoToMove, B4) >= 2)
    {
        offset = 2;
        return oppoToMove;
    }

    // side to move has F3 and both do not have B4
    if (query(sideToMove, F3) > 0 && query(oppoToMove, B4) == 0)
    {
        offset = 3;
        return sideToMove;
    }

    return PIECE_NONE;
}

// Reset the board to empty status. The reset order is critical.
void Board::reset()
{
    // Reset member variables
    pieceCnt = 0;
    sideToMove = BLACK;
    oppoToMove = ~sideToMove;
    key = 0u;
    nullMoveIndex = -1;

    // Fill these arrays with zeros
    material.fill(0);
    score.fill(SCORE_ZERO);
    see.fill(0);
    vectorBoard.fill(0);

    // Reset the initial move list
    mListStack[pieceCnt].reset();

    // Set board array according to the square type
    for (auto m = Move(0); m != MOVE_CAPACITY; ++m)
        board[m] = is_ok(m) ? EMPTY : PIECE_OUT;

    // Initialize interval array
    for (auto p = Piece(0); p != PIECE_NB; ++p)
        for (auto m = Move(0); m != MOVE_CAPACITY; ++m)
            if (is_ok(m))
                for (auto d = Direction(0); d != DIRECTION_NB; ++d)
                {
                    interval[p][index_of(m, d)][index_on(m, d)].set_begin(0); 
                    interval[p][index_of(m, d)][index_on(m, d)].set_end(distance_between(start_of(m, d), end_of(m, d)) + 1);
                }

    // Initialize see array. This array must be initialized because it
    // is non-empty even though there is no piece on the board.
    for (auto p = Piece(0); p != PIECE_NB; ++p)
        for (auto d = Direction(0); d != DIRECTION_NB; ++d)
            for (Move m = Move(0); m != MOVE_CAPACITY; ++m)
                if (is_ok(m))
                    line_update<INC>(p, m, ~d, interval[p][index_of(m, ~d)][index_on(m, ~d)]);

    // Reset transposition table
    TT.clear();
}

// Print the board for test and debug.
std::ostream &operator<<(std::ostream &os, Board &bd)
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
            // else if (bd.query<OPP, DEC>(WHITE, m, F3))
            //     std::cout << "*";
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

#if 1
    // Display F3 packs
    for (auto &i : bd.F3Stack[bd.pieceCnt]) 
    {
        std::cout << std::endl << "[" << i.piece;

        std::cout << " F4a";
        for (auto &m : i.F4a)
            if (m != MOVE_NONE)
                std::cout << " " << m;

        std::cout << " F3d";
        for (auto &m : i.F3d)
            if (m != MOVE_NONE)
                std::cout << " " << m;

        std::cout << "]";
    }
#endif

#ifndef NDEBUG
#if 0
    // Display move list
    MoveGen mg(&bd);
    ExtMove em;
    int offset;

    if (bd.empty() || bd.check_wld_already() != PIECE_NONE)
        return os;

    else if (bd.check_wld(offset) != PIECE_NONE)
    {
        std::cout << std::endl << mg.generate<WLD>();
        return os;
    }

    std::cout << std::endl;
    while ((em = mg.next_move()).move != MOVE_NONE)
        std::cout << em << " ";
#endif
#endif

    return os;
}
