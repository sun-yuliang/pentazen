#include "game/board.h"

#include <mutex>
#include <stdexcept>

namespace PentaZen {

const Patterns                           Board::patterns;
Array<int, MOVE_CAPACITY, DIRECTION_NUM> Board::indexOfTable;
Array<int, MOVE_CAPACITY, DIRECTION_NUM> Board::indexOnTable;
Array<Score, 16384>                      Board::moveScores;

namespace {

void validate_rule(Rule rule) {
    if (rule != FREESTYLE && (BOARD_SIDE != 15 || (rule != STANDARD && rule != RENJU)))
        throw std::invalid_argument("unsupported rule for this board size");
}

Array<ZobristKey, PIECE_NUM, MOVE_CAPACITY> Zobrists;

constexpr Score OrderingWeights[MATERIAL_NUM] = {
    SCORE_ZERO,
    SCORE_ZERO,
    SCORE_ZERO,
    B4SeeScore,
    F3SeeScore,
    B3SeeScore,
    F2SeeScore,
    B2SeeScore,
    F1SeeScore,
    B1SeeScore,
};

Move start_of(Move m, Direction d) {
    while (is_ok(m - D[d]))
        m -= D[d];
    return m;
}

Move end_of(Move m, Direction d) {
    while (is_ok(m + D[d]))
        m += D[d];
    return m;
}

// Pack rows, columns and the two diagonal families into 6*N-2 lines.
// A diagonal starts either on the top edge or on one of the side edges.
int index_of_helper(Move move, Direction direction) {
    if (direction == D_RANK)
        return rank_of(move);
    if (direction == D_FILE)
        return BOARD_SIDE + file_of(move);
    const Move start    = start_of(move, direction);
    const int  diagonal = rank_of(start) == 0 ? file_of(start) : BOARD_SIDE - 1 + rank_of(start);
    return diagonal + (direction == D_MDIAG ? BOARD_SIDE * 2 : BOARD_SIDE * 4 - 1);
}

int index_on_helper(Move move, Direction direction) {
    return distance_between(start_of(move, direction), move);
}

}  // namespace

Board::Board(Rule rule) :
    rule_(rule) {
    validate_rule(rule);
    static std::once_flag initialized;
    std::call_once(initialized, table_init);
    reset();
}

Board::Board(const Board& other) :
    Board(other.rule_) {
    for (Move m : other.history())
        do_move(m);
}

Board& Board::operator=(const Board& other) {
    if (this != &other)
    {
        rule_ = other.rule_;
        reset();
        for (Move m : other.history())
            do_move(m);
    }
    return *this;
}

void Board::set_rule(Rule rule) {
    if (rule_ == rule)
        return;
    validate_rule(rule);
    const std::vector<Move> moves(history().begin(), history().end());
    rule_ = rule;
    reset();
    for (Move m : moves)
        do_move(m);
}

ZobristKey Board::key_after(Move m) const {
    return key ^ Zobrists[sideToMove][m];
}

void Board::update_interval(Move m) {
    const Piece blocked = ~board[m];
    int         lineId, cell;

    for (auto d = Direction(0); d != DIRECTION_NUM; ++d)
    {
        lineId = index_of(m, d);
        cell   = index_on(m, d);

        for (auto i = interval[blocked][lineId][cell].begin(); i != cell; ++i)
            interval[blocked][lineId][i].set_end(cell);

        for (auto i = cell + 1; i != interval[blocked][lineId][cell].end(); ++i)
            interval[blocked][lineId][i].set_begin(cell + 1);
    }
}

void Board::restore_interval(Move m) {
    int lineId, cell;

    for (auto d = Direction(0); d != DIRECTION_NUM; ++d)
    {
        lineId = index_of(m, d);
        cell   = index_on(m, d);

        for (auto i = interval[opponent][lineId][cell].begin();
             i != interval[opponent][lineId][cell].end();
             ++i)
            interval[opponent][lineId][i] = interval[opponent][lineId][cell];
    }
}

void Board::update_candidates(Move m) {
    candidates[stoneCount] = candidates[stoneCount - 1];
    candidates[stoneCount].remove(m);

    for (auto& i : NEIGHBORS)
        if (is_empty(m + i))
            candidates[stoneCount].insert(m + i);
}

void Board::prepare_candidates() {
    if (stoneCount > 0 && !candidatesReady[stoneCount])
    {
        update_candidates(last_move(1));
        candidatesReady[stoneCount] = true;
    }
}

// Update the board after making a move. Update order is critical.
void Board::do_move(Move m) {
    assert(is_ok(m));
    assert(is_empty(m));
    assert(0 <= stoneCount && stoneCount < MOVE_SIZE);

    // Pay for interval splits and candidate lists only when we expand a node.
    if (stoneCount > 0 && !intervalsReady[stoneCount])
    {
        update_interval(last_move(1));
        intervalsReady[stoneCount] = true;
    }

    prepare_candidates();
    board[m]                = sideToMove;
    pieceList[stoneCount++] = m;
    update_patterns(m);
    key ^= Zobrists[sideToMove][m];
    switch_side_to_move();

    intervalsReady[stoneCount]  = false;
    candidatesReady[stoneCount] = false;
}

// Restore the board after taking a piece. Restore order is critical.
void Board::undo_move() {
    assert(0 < stoneCount && stoneCount <= MOVE_SIZE);

    switch_side_to_move();
    Move lastMove   = pieceList[--stoneCount];
    board[lastMove] = EMPTY;
    restore_effects(lastMove);
    restore_lines(lastMove);

    if (intervalsReady[stoneCount + 1])
        restore_interval(lastMove);

    key ^= Zobrists[sideToMove][lastMove];
}

// Generate shared lookup tables once, before any position is initialized.
void Board::table_init() {
    // Map every square to its four line IDs and offsets within those lines.
    for (auto m = Move(0); m != MOVE_CAPACITY; ++m)
        for (auto d = Direction(0); d != DIRECTION_NUM; ++d)
            if (is_ok(m))
            {
                indexOfTable[m][d] = index_of_helper(m, d);
                indexOnTable[m][d] = index_on_helper(m, d);
            }

    // Seven gains and seven losses form a 14-bit ordering index.
    moveScores.fill(SCORE_ZERO);
    for (uint32_t i = 0; i != moveScores.size(); ++i)
    {
        for (auto m = B4; m <= B1; ++m)
            if (i & (1u << (int(m) - int(B4))))
                moveScores[i] += OrderingWeights[m];

        for (auto m = B4; m <= B1; ++m)
        {
            // Forced blocks and open-three defenses have their own move ordering.
            if (m == B4 || m == F3)
                continue;

            if (i & (1u << (int(m) - int(B4) + Effect::SHAPES)))
                moveScores[i] -= OrderingWeights[m];
        }
    }

    // xorshift64* by Sebastiano Vigna (public domain, 2014). Preserve the
    // original seed and iteration order for reproducible position keys.
    uint64_t state = 1070372;
    for (auto i = 0; i != PIECE_NUM; ++i)
        for (auto j = 0; j != MOVE_CAPACITY; ++j)
        {
            state ^= state >> 12;
            state ^= state << 25;
            state ^= state >> 27;
            Zobrists[i][j] = state * 2685821657736338717ULL;
        }
}

// Reset the board to empty status. The reset order is critical.
void Board::reset() {
    stoneCount = 0;
    sideToMove = BLACK;
    opponent   = ~sideToMove;
    key        = 0;

    // Later frames are overwritten when their parent is expanded.
    changes[0].fill(0);
    newThrees[0].fill(0);
    fourDefense[0] = MOVE_NONE;
    openThrees[0].clear();
    material[0].fill(0);
    score[0].fill(SCORE_ZERO);
    effects.fill(0);
    lines.fill(0);
    intervalsReady.fill(0);
    candidatesReady.fill(0);

    candidates[stoneCount].reset();

    for (auto m = Move(0); m != MOVE_CAPACITY; ++m)
        board[m] = is_ok(m) ? EMPTY : PIECE_OUT;

    // Every line starts unbroken. Diagonals may be shorter than the board.
    for (auto p = Piece(0); p != PIECE_NUM; ++p)
        for (auto m = Move(0); m != MOVE_CAPACITY; ++m)
            if (is_ok(m))
                for (auto d = Direction(0); d != DIRECTION_NUM; ++d)
                {
                    interval[p][index_of(m, d)][index_on(m, d)].set_begin(0);
                    interval[p][index_of(m, d)][index_on(m, d)].set_end(
                        distance_between(start_of(m, d), end_of(m, d)) + 1);
                }

    // A single stone can create a weak shape even on an empty line.
    for (auto p = BLACK; p != PIECE_NUM; ++p)
        for (auto m = Move(0); m != MOVE_CAPACITY; ++m)
            if (is_ok(m))
                for (auto d = D_RANK; d != DIRECTION_NUM; ++d)
                {
                    const auto line     = index_of(m, d);
                    const auto i        = index_on(m, d);
                    const auto length   = interval[p][line][i].length();
                    effects[p][line][i] = patterns.lookup(rule_, p, 0, length)[i + 1];
                }
    intervalsReady[stoneCount]  = true;
    candidatesReady[stoneCount] = true;
}

}  // namespace PentaZen
