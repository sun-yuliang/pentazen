#pragma once

#include "core/array.h"
#include "core/types.h"
#include "eval/patterns.h"
#include "game/move_list.h"

#include <array>
#include <span>
#include <vector>

namespace PentaZen {

enum Operation {
    INC,
    DEC
};

class Board;

// Half-open stretch of a line not interrupted by an opposing stone.
struct Interval {
    void init(int bg, int ed) {
        begin_p = bg;
        end_p   = ed;
    }
    int  begin() const { return begin_p; }
    int  end() const { return end_p; }
    int  length() const { return end_p - begin_p; }
    void set_begin(int bg) { begin_p = bg; }
    void set_end(int ed) { end_p = ed; }

private:
    int begin_p;
    int end_p;
};

// Track the moves that turn a three into an open four and those that stop it.
// A threat is identified by its owner and its line, as in the 2021 engine.
struct OpenThree {
    Piece               piece;
    Move                move;
    Direction           direction;
    int                 line;
    std::array<Move, 2> attacks{};
    std::array<Move, 3> defenses{};
    bool                fresh = true;

    bool operator==(const OpenThree& rhs) const { return piece == rhs.piece && line == rhs.line; }
    bool valid() const { return attacks[0] != MOVE_NONE && defenses[0] != MOVE_NONE; }
    void update(const Board& board);
};

// One board belongs to one search worker. Copying or changing rules replays
// the history so derived data can never refer to a previous rule or worker.
class Board {
    friend struct OpenThree;
    friend class MovePicker;

public:
    explicit Board(Rule rule = FREESTYLE);
    Board(const Board& other);
    Board& operator=(const Board& other);

    Rule  rule() const { return rule_; }
    Piece side_to_move() const { return sideToMove; }
    Piece other_side() const { return opponent; }
    Piece at(Move m) const {
        assert(is_ok(m));
        return board[m];
    }
    int                   size() const { return stoneCount; }
    ZobristKey            hash() const { return key; }
    std::span<const Move> history() const {
        return {pieceList.data(), static_cast<size_t>(stoneCount)};
    }
    void set_rule(Rule rule);
    void reset();

    bool is_empty() const;
    bool is_empty(Move m) const;
    Move last_move(int n) const;
    Move block_four() const;

    ZobristKey key_after(Move m) const;

    int  count(Piece p, Material m) const;
    int  change(Piece p, Material m) const;
    int  vcf_lines(Piece p, Move m) const;
    int  created(Piece p, Move m, Material shape) const;
    int  blocked(Piece p, Move m, Material shape) const;
    bool is_quiet() const;

    Score move_score(Move m) const;
    Score evaluate() const;

    void do_move(Move m);
    void undo_move();

    Piece outcome() const;
    Piece forced_outcome(int& offset) const;
    bool  is_foul(Move m);

private:
    void                  switch_side_to_move();
    bool                  black_foul() const;
    Rule                  rule_;
    static const Patterns patterns;
    int                   stoneCount;
    Piece                 sideToMove;
    Piece                 opponent;
    ZobristKey            key;

    // Helper tables
    static Array<int, MOVE_CAPACITY, DIRECTION_NUM> indexOfTable;
    static Array<int, MOVE_CAPACITY, DIRECTION_NUM> indexOnTable;
    static Array<Score, 16384>                      moveScores;

    // High level helpers
    int  index_of(Move m, Direction d) const;
    int  index_on(Move m, Direction d) const;
    void update_lines(Move m);
    void restore_lines(Move m);
    void update_patterns(Move m);
    void restore_effects(Move m);
    void update_interval(Move m);
    void restore_interval(Move m);
    void update_candidates(Move m);
    void prepare_candidates();

    // Low level helpers
    int line_bits(Piece p, int lineId, const Interval& segment) const;
    int affected_lines(Piece p, Move m, uint32_t mask) const;
    template<Operation>
    void        line_update(Piece p, Move m, Direction d, const Interval& segment);
    void        update_open_threes();
    static void table_init();

    // Index reversible data by the number of stones. Shared line caches
    // use a smaller undo log containing just the four affected directions.
    Array<Move, MOVE_SIZE>                                            pieceList;
    Array<Piece, MOVE_CAPACITY>                                       board;
    Array<int16_t, STACK_SIZE, PIECE_NUM, MATERIAL_NUM>               changes;
    Array<int16_t, STACK_SIZE, PIECE_NUM, MATERIAL_NUM>               material;
    Array<Score, STACK_SIZE, PIECE_NUM>                               score;
    Array<uint32_t, STACK_SIZE, PIECE_NUM, DIRECTION_NUM, BOARD_SIDE> savedEffects;
    Array<uint32_t, PIECE_NUM, VECTOR_SIZE, BOARD_SIDE>               effects;
    Array<uint32_t, PIECE_NUM, VECTOR_SIZE>                           lines;
    Array<Interval, PIECE_NUM, VECTOR_SIZE, BOARD_SIDE>               interval;
    Array<MoveList<Move>, STACK_SIZE>                                 candidates;
    Array<std::vector<OpenThree>, STACK_SIZE>                         openThrees;
    Array<Move, STACK_SIZE>                                           fourDefense;
    Array<bool, STACK_SIZE>                                           intervalsReady;
    Array<bool, STACK_SIZE>                                           candidatesReady;
    Array<int, STACK_SIZE, PIECE_NUM>                                 newThrees;
};

inline bool Board::is_empty() const {
    return stoneCount == 0;
}

inline bool Board::is_empty(Move m) const {
    return m < MOVE_CAPACITY && board[m] == EMPTY;
}

inline Move Board::last_move(int n) const {
    assert(n >= 1 && stoneCount >= n);

    return pieceList[stoneCount - n];
}

inline Move Board::block_four() const {
    return fourDefense[stoneCount];
}

inline void Board::switch_side_to_move() {
    sideToMove = ~sideToMove;
    opponent   = ~opponent;
}

inline int Board::count(Piece p, Material m) const {
    return material[stoneCount][p][m];
}

inline int Board::change(Piece p, Material m) const {
    return changes[stoneCount][p][m];
}

inline int Board::affected_lines(Piece p, Move m, uint32_t mask) const {
    assert(is_ok(m));
    int count = 0;
    for (auto d = D_RANK; d != DIRECTION_NUM; ++d)
        count += (effects[p][index_of(m, d)][index_on(m, d)] & mask) != 0;
    return count;
}

inline int Board::vcf_lines(Piece p, Move m) const {
    return affected_lines(p, m, Effect::VCF);
}

inline int Board::created(Piece p, Move m, Material shape) const {
    assert(shape <= B1);
    return affected_lines(p, m, 1u << shape);
}

inline int Board::blocked(Piece p, Move m, Material shape) const {
    assert(B4 <= shape && shape <= B1);
    return affected_lines(~p, m, 1u << (shape + Effect::BLOCK_LOSS));
}

inline bool Board::is_quiet() const {
    return !count(BLACK, B4) && !count(BLACK, F3) && !count(WHITE, B4) && !count(WHITE, F3);
}

// Both players use the same seven gain bits and seven loss bits for
// ordering. The opponent's slice describes the effect of our block.
inline Score Board::move_score(Move m) const {
    Score result = SCORE_ZERO;
    for (auto d = D_RANK; d != DIRECTION_NUM; ++d)
    {
        const int  line  = index_of(m, d);
        const int  cell  = index_on(m, d);
        const auto own   = effects[sideToMove][line][cell];
        const auto other = effects[opponent][line][cell];
        const int  start = B4 + Effect::BLOCK_GAIN;
        result += moveScores[get_bits(own, B4, start)]
                - moveScores[get_bits(other, start, start + Effect::BLOCK_GAIN)];
    }
    return result;
}

// Return static evaluation for side to move
inline Score Board::evaluate() const {
    return stoneCount > 0 ? (score[stoneCount][sideToMove] - score[stoneCount][opponent]
                             + score[stoneCount - 1][sideToMove] - score[stoneCount - 1][opponent])
                                / 2
                          : SCORE_ZERO;
}

inline int Board::index_of(Move m, Direction d) const {
    return indexOfTable[m][d];
}

inline int Board::index_on(Move m, Direction d) const {
    return indexOnTable[m][d];
}

inline void Board::update_lines(Move m) {
    for (auto d = Direction(0); d != DIRECTION_NUM; ++d)
        set_bit<uint32_t>(lines[sideToMove][index_of(m, d)], index_on(m, d));
}

inline void Board::restore_lines(Move m) {
    for (auto d = Direction(0); d != DIRECTION_NUM; ++d)
        reset_bit<uint32_t>(lines[sideToMove][index_of(m, d)], index_on(m, d));
}

inline int Board::line_bits(Piece p, int lineId, const Interval& segment) const {
    return get_bits<uint32_t>(lines[p][lineId], segment.begin(), segment.end());
}

}  // namespace PentaZen
