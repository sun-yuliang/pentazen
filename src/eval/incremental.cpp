#include "game/board.h"

#include <algorithm>
#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>

namespace PentaZen {
namespace {

// The classifier orders shapes from C6 to B1. The three strongest shapes
// are handled by the rules before a static score can decide a search.
constexpr std::array<Score, MATERIAL_COUNT>
    EVALUATION_WEIGHTS{0, 0, 0, 364, 364, 99, 99, 29, 31, 8};
constexpr std::array<Score, MATERIAL_COUNT>
    ORDERING_WEIGHTS{0, 0, 0, 2048, 2048, 256, 256, 16, 16, 1};

// A move and an opponent block each use seven gain bits and seven loss bits.
// B4 and F3 defenses have dedicated ordering, so omit their loss penalties.
constexpr unsigned ORDERING_MASK = (1u << (2 * Effect::SHAPES)) - 1;
const auto         MOVE_SCORES   = [] {
    std::array<std::int16_t, ORDERING_MASK + 1> scores{};
    for (unsigned index = 0; index < scores.size(); ++index)
    {
        Score score = 0;
        for (int shape = B4; shape <= B1; ++shape)
        {
            const unsigned gain = 1u << (shape - B4);
            if (index & gain)
                score += ORDERING_WEIGHTS[shape];
            if (shape > F3 && (index & (gain << Effect::SHAPES)))
                score -= ORDERING_WEIGHTS[shape];
        }
        scores[index] = static_cast<std::int16_t>(score);
    }
    return scores;
}();

bool makes_open_four(const Board& board, Color color, Move move) noexcept {
    const int fours = board.created(color, move, F4);
    if (!fours)
        return false;
    if (board.rule() != Rule::Renju || color != Color::Black)
        return true;

    // Preserve the original local Renju test for a legal extension.
    return fours == 1 && !board.created(color, move, C6) && !board.created(color, move, B4)
        && board.created(color, move, F3) <= 1;
}

}  // namespace

Score Board::move_score(Move move) const noexcept {
    assert(move.valid());
    Score score = 0;
    for (const auto& location : CROSSINGS[move.index()])
    {
        const auto own   = lines_[color_index(sideToMove_)][location.id].effects[location.offset];
        const auto other = lines_[color_index(other_side())][location.id].effects[location.offset];
        score += MOVE_SCORES[(own >> B4) & ORDERING_MASK]
               - MOVE_SCORES[(other >> (B4 + Effect::BLOCK_GAIN)) & ORDERING_MASK];
    }
    return score;
}

Score Board::evaluate() const noexcept {
    if (is_empty())
        return 0;
    const auto difference = [this](const State& state) {
        return state.side(sideToMove_).score - state.side(other_side()).score;
    };
    // Preserve the 2021 signed 16-bit sum before rounding toward zero.
    const int sum = difference(current()) + difference(states_[stoneCount_ - 1]);
    return static_cast<std::int16_t>(sum) / 2;
}

void OpenThree::update(const Board& board) noexcept {
    attacks.fill({});
    defenses.fill({});
    std::size_t attackCount  = 0;
    std::size_t defenseCount = 0;
    for (int step = -4; step <= 4; ++step)
    {
        const Move move = origin.offset(step * stride);
        if (!board.is_empty(move))
            continue;
        if (attackCount < attacks.size() && makes_open_four(board, color, move))
            attacks[attackCount++] = move;
        if (defenseCount < defenses.size() && board.blocked(opposite(color), move, F3))
            defenses[defenseCount++] = move;
    }
}

template<Board::Update Operation>
void Board::update_segment(Color color, Move move, const LineLocation& location, Interval segment) {
    auto& row = line(color, location.id);
    if (segment.length() < 5)
    {
        if constexpr (Operation == Update::Add)
            std::fill(row.effects.begin() + segment.begin, row.effects.begin() + segment.end, 0u);
        return;
    }

    const auto bits = (row.bits >> segment.begin) & ((1u << segment.length()) - 1);
    if constexpr (Operation == Update::Remove)
    {
        if (!bits)
            return;
    }

    const auto&   pattern  = patterns_.lookup(rule_, color, bits, segment.length());
    auto&         material = current().side(color);
    constexpr int SIGN     = Operation == Update::Add ? 1 : -1;
    auto          codes    = pattern.codes;
    for (int i = 0; i < CODES_PER_WORD && (codes & CODE_END) != CODE_END; ++i, codes >>= CODE_BITS)
    {
        const auto shape = static_cast<Material>(codes & CODE_END);
        assert(shape <= B1);
        material.changes[shape] += SIGN;
        material.score =
            static_cast<std::int16_t>(material.score + SIGN * EVALUATION_WEIGHTS[shape]);
        if constexpr (Operation == Update::Add)
        {
            if (shape != F3)
                continue;
            const OpenThree threat{color, move, location.stride, location.id};
            auto&           threes = current().threes;
            if (std::ranges::find(threes, threat) == threes.end())
                threes.push_back(threat);
        }
    }

    if constexpr (Operation == Update::Add)
    {
        for (int i = segment.begin; i < segment.end; ++i)
        {
            const auto effect = pattern.effects[i - segment.begin];
            row.effects[i]    = effect;
            if (effect & Effect::mask(B4, Effect::BLOCK_LOSS))
                current().fourDefense = move.offset(location.stride * (i - location.offset));
        }
    }
}

void Board::update_open_threes() noexcept {
    auto& state = current();
    for (auto& threat : state.threes)
        threat.update(*this);
    std::erase_if(state.threes, [](const OpenThree& threat) { return !threat.valid(); });

    for (auto& side : state.material)
        side.counts[F3] = 0;
    for (auto& threat : state.threes)
    {
        auto& side = state.side(threat.color);
        ++side.counts[F3];
        // A new three can replace an old one on the same move. The net
        // change alone would miss a double-three foul.
        if (threat.fresh)
            ++side.newThrees;
        threat.fresh = false;
    }
    for (const Color color : COLORS)
    {
        auto&       side   = state.side(color);
        const auto& parent = states_[stoneCount_ - 1].side(color);
        side.changes[F3]   = static_cast<std::int16_t>(side.counts[F3] - parent.counts[F3]);
    }
}

void Board::update_patterns(Move move) {
    auto&       state  = current();
    const auto& parent = states_[stoneCount_ - 1];
    state.threes       = parent.threes;
    state.fourDefense  = parent.fourDefense;
    for (const Color color : COLORS)
    {
        auto& side  = state.side(color);
        side.counts = parent.side(color).counts;
        side.score  = parent.side(color).score;
        side.changes.fill(0);
        side.newThrees = 0;
    }

    const auto& crossings = CROSSINGS[move.index()];
    for (std::size_t i = 0; i < crossings.size(); ++i)
    {
        const auto& location = crossings[i];
        const int   cell     = location.offset;
        for (const Color color : COLORS)
        {
            const auto& row                           = line(color, location.id);
            state.savedEffects[color_index(color)][i] = row.effects;
            update_segment<Update::Remove>(color, move, location, row.intervals[cell]);
        }

        // Our segment stays connected. For the opponent only the two
        // stretches on either side of the move still contribute.
        auto& own = line(sideToMove_, location.id);
        own.bits |= 1u << cell;
        update_segment<Update::Add>(sideToMove_, move, location, own.intervals[cell]);
        const auto blocked = line(other_side(), location.id).intervals[cell];
        update_segment<Update::Add>(other_side(), move, location, {blocked.begin, cell});
        update_segment<Update::Add>(other_side(), move, location, {cell + 1, blocked.end});
    }

    for (auto& side : state.material)
        for (const Material shape : MATERIALS)
            side.counts[shape] += side.changes[shape];
    update_open_threes();
}

}  // namespace PentaZen
