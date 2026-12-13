#pragma once

#include "core/types.h"
#include "eval/patterns.h"
#include "game/geometry.h"
#include "game/move_list.h"

#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace PentaZen {

enum class Outcome {
    Ongoing,
    BlackWin,
    WhiteWin,
    Draw,
};

[[nodiscard]] constexpr Outcome win_for(Color color) noexcept {
    return color == Color::Black ? Outcome::BlackWin : Outcome::WhiteWin;
}

struct ForcedOutcome {
    Outcome outcome  = Outcome::Ongoing;
    int     distance = 0;
};

class Board;

/// The original evaluator tracks at most one open three per color and line.
struct OpenThree {
    Color               color;
    Move                origin;
    int                 stride;
    int                 line;
    std::array<Move, 2> attacks{};
    std::array<Move, 3> defenses{};
    bool                fresh = true;

    [[nodiscard]] bool operator==(const OpenThree& other) const noexcept {
        return color == other.color && line == other.line;
    }
    [[nodiscard]] bool valid() const noexcept {
        return attacks.front().valid() && defenses.front().valid();
    }
    void update(const Board& board) noexcept;
};

/// Each worker owns its board. Copies and rule changes rebuild derived state
/// by replaying the history in the original order.
class Board {
public:
    explicit Board(Rule rule = Rule::Freestyle);
    Board(const Board& other);
    Board& operator=(const Board& other);

    void set_rule(Rule rule);
    void reset() noexcept;

    [[nodiscard]] Rule  rule() const noexcept { return rule_; }
    [[nodiscard]] Color side_to_move() const noexcept { return sideToMove_; }
    [[nodiscard]] Color other_side() const noexcept { return opposite(sideToMove_); }
    [[nodiscard]] int   size() const noexcept { return stoneCount_; }
    [[nodiscard]] bool  is_empty() const noexcept { return stoneCount_ == 0; }
    [[nodiscard]] bool  is_empty(Move move) const noexcept {
        return move.index() < PADDED_CELLS && cells_[move.index()] == Cell::Empty;
    }
    [[nodiscard]] Cell at(Move move) const noexcept {
        assert(move.valid());
        return cells_[move.index()];
    }
    [[nodiscard]] std::span<const Move> history() const noexcept {
        return std::span{history_}.first(stoneCount_);
    }
    [[nodiscard]] Move last_move(int back = 1) const noexcept {
        assert(back >= 1 && back <= stoneCount_);
        return history_[stoneCount_ - back];
    }

    [[nodiscard]] ZobristKey hash() const noexcept { return key_; }
    [[nodiscard]] ZobristKey key_after(Move move) const noexcept;

    /// The views refer to the current ply. Expand candidates only on demand.
    [[nodiscard]] const MoveList<Move>&      candidates() noexcept;
    [[nodiscard]] std::span<const OpenThree> open_threes() const noexcept {
        return current().threes;
    }
    [[nodiscard]] Move block_four() const noexcept { return current().fourDefense; }

    [[nodiscard]] int count(Color color, Material shape) const noexcept {
        return current().side(color).counts[shape];
    }
    [[nodiscard]] int change(Color color, Material shape) const noexcept {
        return current().side(color).changes[shape];
    }
    [[nodiscard]] int vcf_lines(Color color, Move move) const noexcept {
        return affected_lines(color, move, Effect::VCF);
    }
    [[nodiscard]] int created(Color color, Move move, Material shape) const noexcept {
        return affected_lines(color, move, Effect::mask(shape));
    }
    [[nodiscard]] int blocked(Color color, Move move, Material shape) const noexcept {
        assert(shape >= B4);
        return affected_lines(opposite(color), move, Effect::mask(shape, Effect::BLOCK_LOSS));
    }
    [[nodiscard]] bool is_quiet() const noexcept {
        return !count(Color::Black, B4) && !count(Color::Black, F3) && !count(Color::White, B4)
            && !count(Color::White, F3);
    }

    [[nodiscard]] Score move_score(Move move) const noexcept;
    [[nodiscard]] Score evaluate() const noexcept;

    /// Requires an empty playable square. Each call creates one undo frame.
    void do_move(Move move);
    void undo_move() noexcept;

    [[nodiscard]] Outcome outcome() const noexcept;
    /// Includes tactical conclusions up to three plies beyond the current position.
    [[nodiscard]] ForcedOutcome forced_outcome() const noexcept;
    /// Tests Black's forbidden points even when White is to move.
    [[nodiscard]] bool is_foul(Move move);

private:
    // A half-open stretch uninterrupted by an opposing stone.
    struct Interval {
        int               begin;
        int               end;
        [[nodiscard]] int length() const noexcept { return end - begin; }
    };

    using Effects = std::array<std::uint32_t, BOARD_SIDE>;
    struct Line {
        std::uint32_t                    bits;
        Effects                          effects;
        std::array<Interval, BOARD_SIDE> intervals;
    };

    struct MaterialState {
        std::array<std::int16_t, MATERIAL_COUNT> counts;
        std::array<std::int16_t, MATERIAL_COUNT> changes;
        std::int16_t                             score;
        int                                      newThrees;
    };

    // The child owns the four pre-move effect rows needed to undo its move.
    // Parent candidates and material stay intact across all child searches.
    struct State {
        std::array<MaterialState, COLORS.size()>                        material;
        std::vector<OpenThree>                                          threes;
        Move                                                            fourDefense;
        MoveList<Move>                                                  candidates;
        bool                                                            candidatesReady;
        bool                                                            intervalsSplit;
        std::array<std::array<Effects, DIRECTION_COUNT>, COLORS.size()> savedEffects;

        MaterialState&       side(Color color) noexcept { return material[color_index(color)]; }
        const MaterialState& side(Color color) const noexcept {
            return material[color_index(color)];
        }
    };

    [[nodiscard]] State&       current() noexcept { return states_[stoneCount_]; }
    [[nodiscard]] const State& current() const noexcept { return states_[stoneCount_]; }
    [[nodiscard]] Line&        line(Color color, int id) noexcept {
        return lines_[color_index(color)][id];
    }

    [[nodiscard]] int affected_lines(Color color, Move move, std::uint32_t mask) const noexcept {
        assert(move.valid());
        const auto& lines = lines_[color_index(color)];
        int         count = 0;
        for (const auto& location : CROSSINGS[move.index()])
            count += (lines[location.id].effects[location.offset] & mask) != 0;
        return count;
    }

    void               replay(Rule rule, std::span<const Move> moves);
    void               split_intervals(Move move) noexcept;
    void               prepare_candidates() noexcept;
    void               update_patterns(Move move);
    void               update_open_threes() noexcept;
    [[nodiscard]] bool black_foul() const noexcept;

    enum class Update {
        Add,
        Remove
    };
    template<Update Operation>
    void update_segment(Color color, Move move, const LineLocation& location, Interval segment);

    Rule                                                    rule_;
    Patterns                                                patterns_;
    int                                                     stoneCount_;
    Color                                                   sideToMove_;
    ZobristKey                                              key_;
    std::array<Move, BOARD_CELLS>                           history_;
    std::array<Cell, PADDED_CELLS>                          cells_;
    std::array<std::array<Line, LINE_COUNT>, COLORS.size()> lines_;
    std::array<State, BOARD_CELLS + 1>                      states_;
};

/// Restores a speculative move on every return path, including a search stop.
class [[nodiscard]] ScopedMove {
public:
    ScopedMove(Board& board, Move move) :
        board_(board) {
        board_.do_move(move);
    }
    ~ScopedMove() { board_.undo_move(); }

    ScopedMove(const ScopedMove&)            = delete;
    ScopedMove& operator=(const ScopedMove&) = delete;

private:
    Board& board_;
};

}  // namespace PentaZen
