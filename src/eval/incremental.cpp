#include "game/board.h"

namespace PentaZen {
namespace {
constexpr Score EvaluationWeights[MATERIAL_NUM] = {
    SCORE_ZERO,
    SCORE_ZERO,
    SCORE_ZERO,
    B4Score,
    F3Score,
    B3Score,
    F2Score,
    B2Score,
    F1Score,
    B1Score,
};

}  // namespace

void OpenThree::update(const Board& board) {
    attacks.fill(MOVE_NONE);
    defenses.fill(MOVE_NONE);
    size_t     attackCount  = 0;
    size_t     defenseCount = 0;
    const bool restricted   = board.rule() == RENJU && piece == BLACK;
    for (int i = -4; i <= 4; ++i)
    {
        const Move m = move + i * D[direction];
        if (!board.is_empty(m))
            continue;
        const int fours = board.created(piece, m, F4);
        if (attackCount < attacks.size() && fours
            && (!restricted
                || (fours == 1 && !board.created(piece, m, C6) && !board.created(piece, m, B4)
                    && board.created(piece, m, F3) <= 1)))
            attacks[attackCount++] = m;
        if (defenseCount < defenses.size() && board.blocked(~piece, m, F3))
            defenses[defenseCount++] = m;
    }
}

// Remove the old contribution before changing occupancy. Then insert the
// mover's line and the two stretches that remain available to the opponent.
template<Operation operation>
void Board::line_update(Piece p, Move m, Direction d, const Interval& segment) {
    const auto line = index_of(m, d);
    if (segment.length() < 5)
    {
        if constexpr (operation == INC)
            std::fill(effects[p][line].begin() + segment.begin(),
                      effects[p][line].begin() + segment.end(),
                      0u);
        return;
    }
    const auto bits = line_bits(p, line, segment);
    if constexpr (operation == DEC)
        if (!bits)
            return;
    const auto&   row   = patterns.lookup(rule_, p, bits, segment.length());
    constexpr int sign  = operation == INC ? 1 : -1;
    uint32_t      codes = row[0];
    for (int i = 0; i < 8 && (codes & 15u) != MATERIAL_NONE; ++i, codes >>= 4)
    {
        const auto shape = Material(codes & 15u);
        changes[stoneCount][p][shape] += sign;
        score[stoneCount][p] += sign * int(EvaluationWeights[shape]);
        if constexpr (operation == INC)
            if (shape == F3)
            {
                OpenThree threat{p, m, d, line};
                auto&     threes = openThrees[stoneCount];
                if (std::ranges::find(threes, threat) == threes.end())
                    threes.push_back(threat);
            }
    }
    if constexpr (operation == INC)
    {
        for (int i = segment.begin(); i < segment.end(); ++i)
        {
            const uint32_t effect = row[1 + i - segment.begin()];
            effects[p][line][i]   = effect;
            if (effect & (1u << (B4 + Effect::BLOCK_LOSS)))
                fourDefense[stoneCount] = m + D[d] * (i - index_on(m, d));
        }
    }
}

void Board::update_open_threes() {
    auto& threes = openThrees[stoneCount];
    for (auto& threat : threes)
        threat.update(*this);
    std::erase_if(threes, [](const auto& t) { return !t.valid(); });
    for (auto p = BLACK; p != PIECE_NUM; ++p)
        material[stoneCount][p][F3] = 0;
    for (auto& threat : threes)
    {
        ++material[stoneCount][threat.piece][F3];
        // A move can create a new three while destroying an old one.
        // The net change alone would miss this Renju foul.
        if (threat.fresh)
            ++newThrees[stoneCount][threat.piece];
        threat.fresh = false;
    }
    for (auto p = BLACK; p != PIECE_NUM; ++p)
        changes[stoneCount][p][F3] =
            static_cast<int16_t>(count(p, F3) - material[stoneCount - 1][p][F3]);
}

void Board::update_patterns(Move m) {
    // Only the four lines through this move can change.
    changes[stoneCount].fill(0);
    newThrees[stoneCount].fill(0);
    material[stoneCount]    = material[stoneCount - 1];
    score[stoneCount]       = score[stoneCount - 1];
    openThrees[stoneCount]  = openThrees[stoneCount - 1];
    fourDefense[stoneCount] = fourDefense[stoneCount - 1];

    // Save related effects array elements in effects stack for restoring
    for (auto p = Piece(0); p != PIECE_NUM; ++p)
        for (auto d = Direction(0); d != DIRECTION_NUM; ++d)
            savedEffects[stoneCount - 1][p][d] = effects[p][index_of(m, d)];

    // Subtract old info on four directions
    for (auto p = Piece(0); p != PIECE_NUM; ++p)
        for (auto d = Direction(0); d != DIRECTION_NUM; ++d)
            line_update<DEC>(p, m, d, interval[p][index_of(m, d)][index_on(m, d)]);

    // Update vector board
    update_lines(m);

    int      lineId, cell;
    Interval split;

    // Update line info on four directions
    for (auto d = Direction(0); d != DIRECTION_NUM; ++d)
    {
        lineId = index_of(m, d);
        cell   = index_on(m, d);

        line_update<INC>(sideToMove, m, d, interval[sideToMove][lineId][cell]);

        split.init(interval[opponent][lineId][cell].begin(), cell);
        line_update<INC>(opponent, m, d, split);

        split.init(cell + 1, interval[opponent][lineId][cell].end());
        line_update<INC>(opponent, m, d, split);
    }

    // Add changes to material
    for (auto p = Piece(0); p != PIECE_NUM; ++p)
        for (auto i = Material(0); i != MATERIAL_NUM; ++i)
            material[stoneCount][p][i] += changes[stoneCount][p][i];

    // Update F3 packs
    update_open_threes();
}

// Copy the backup info in savedEffects to the related effects elements
void Board::restore_effects(Move m) {
    for (auto p = Piece(0); p != PIECE_NUM; ++p)
        for (auto d = Direction(0); d != DIRECTION_NUM; ++d)
            effects[p][index_of(m, d)] = savedEffects[stoneCount][p][d];
}

}  // namespace PentaZen
