#include "game/board.h"

#include <algorithm>
#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <stdexcept>

namespace PentaZen {
namespace {

// xorshift64* by Sebastiano Vigna (public domain, 2014). The 2021 seed and
// traversal include the wall cells so keys are identical across builds.
constexpr auto ZOBRIST_KEYS = [] {
    std::array<std::array<ZobristKey, PADDED_CELLS>, COLORS.size()> keys{};
    std::uint64_t                                                   state = 1070372;
    for (auto& side : keys)
    {
        for (auto& key : side)
        {
            state ^= state >> 12;
            state ^= state << 25;
            state ^= state >> 27;
            key = state * 2685821657736338717ULL;
        }
    }
    return keys;
}();

void validate_rule(Rule rule) {
    if (!supported(rule))
        throw std::invalid_argument("unsupported rule for this board size");
}

}  // namespace

Board::Board(Rule rule) :
    rule_(rule) {
    validate_rule(rule_);
    reset();
}

Board::Board(const Board& other) {
    replay(other.rule_, other.history());
}

Board& Board::operator=(const Board& other) {
    if (this != &other)
        replay(other.rule_, other.history());
    return *this;
}

void Board::replay(Rule rule, std::span<const Move> moves) {
    rule_ = rule;
    reset();
    for (const Move move : moves)
        do_move(move);
}

void Board::set_rule(Rule rule) {
    if (rule_ == rule)
        return;
    validate_rule(rule);
    const auto moves = history_;
    replay(rule, std::span{moves}.first(stoneCount_));
}

void Board::reset() noexcept {
    stoneCount_ = 0;
    sideToMove_ = Color::Black;
    key_        = 0;

    auto& root    = current();
    root.material = {};
    root.threes.clear();
    root.fourDefense = {};
    root.candidates.clear();
    root.candidatesReady = true;
    root.intervalsSplit  = false;

    cells_.fill(Cell::Wall);
    for (const Move move : ALL_MOVES)
    {
        cells_[move.index()] = Cell::Empty;
        for (const auto& location : CROSSINGS[move.index()])
        {
            // Visit each line once, including the short edge diagonals.
            if (location.offset != 0)
                continue;
            for (const Color color : COLORS)
            {
                auto& row = line(color, location.id);
                row.bits  = 0;
                row.intervals.fill({0, location.length});
                row.effects = patterns_.lookup(rule_, color, 0, location.length).effects;
            }
        }
    }
}

ZobristKey Board::key_after(Move move) const noexcept {
    assert(move.valid());
    return key_ ^ ZOBRIST_KEYS[color_index(sideToMove_)][move.index()];
}

void Board::split_intervals(Move move) noexcept {
    // Only the opponent of the last mover sees a split. Leave the interval
    // at the occupied point untouched so undo can recover both halves.
    const Color blocked = cells_[move.index()] == Cell::Black ? Color::White : Color::Black;
    for (const auto& location : CROSSINGS[move.index()])
    {
        auto&      intervals = line(blocked, location.id).intervals;
        const int  cell      = location.offset;
        const auto segment   = intervals[cell];
        for (int i = segment.begin; i < cell; ++i)
            intervals[i].end = cell;
        for (int i = cell + 1; i < segment.end; ++i)
            intervals[i].begin = cell + 1;
    }
    current().intervalsSplit = true;
}

void Board::prepare_candidates() noexcept {
    auto& state = current();
    if (state.candidatesReady)
        return;

    const Move move  = last_move();
    state.candidates = states_[stoneCount_ - 1].candidates;
    state.candidates.remove(move);
    for (const int delta : NEIGHBORS)
    {
        const Move neighbor = move.offset(delta);
        if (is_empty(neighbor))
            state.candidates.insert(neighbor);
    }
    state.candidatesReady = true;
}

const MoveList<Move>& Board::candidates() noexcept {
    prepare_candidates();
    return current().candidates;
}

void Board::do_move(Move move) {
    assert(move.valid() && is_empty(move) && stoneCount_ < BOARD_CELLS);

    // Leaves need evaluation but never need their own split or candidate list.
    if (!is_empty() && !current().intervalsSplit)
        split_intervals(last_move());
    prepare_candidates();

    cells_[move.index()]      = stone(sideToMove_);
    history_[stoneCount_++]   = move;
    current().intervalsSplit  = false;
    current().candidatesReady = false;
    update_patterns(move);
    key_        = key_after(move);
    sideToMove_ = other_side();
}

void Board::undo_move() noexcept {
    assert(!is_empty());
    const Move  move      = last_move();
    const auto& child     = current();
    const auto& crossings = CROSSINGS[move.index()];
    const Color mover     = other_side();
    for (std::size_t i = 0; i < crossings.size(); ++i)
    {
        const auto& location = crossings[i];
        for (const Color color : COLORS)
            line(color, location.id).effects = child.savedEffects[color_index(color)][i];
        line(mover, location.id).bits &= ~(1u << location.offset);

        if (child.intervalsSplit)
        {
            auto&      intervals = line(sideToMove_, location.id).intervals;
            const auto segment   = intervals[location.offset];
            std::fill(intervals.begin() + segment.begin, intervals.begin() + segment.end, segment);
        }
    }

    --stoneCount_;
    cells_[move.index()] = Cell::Empty;
    sideToMove_          = mover;
    key_                 = key_after(move);
}

}  // namespace PentaZen
