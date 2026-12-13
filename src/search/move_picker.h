#pragma once

#include "game/board.h"
#include "search/search_types.h"

namespace PentaZen {

/// Offer a valid cached refutation first. Score the remaining candidates
/// only if the caller continues past that move.
class MovePicker {
public:
    explicit MovePicker(Board& board, int ply = MAX_PLY, MoveHints hints = {}) noexcept;
    [[nodiscard]] ScoredMove forced_move(ForcedOutcome result);
    [[nodiscard]] ScoredMove next_move() noexcept;
    [[nodiscard]] int        size() const noexcept { return moves_.size(); }
    void                     generate_vcf(bool root) noexcept;

private:
    [[nodiscard]] Score score_of(Move move) const noexcept;
    void                generate() noexcept;
    void                consider_four(Move move) noexcept;

    Board&                board_;
    const MoveList<Move>& candidates_;
    int                   ply_;
    MoveHints             hints_;
    MoveList<ScoredMove>  moves_;
    int                   picked_    = 0;
    bool                  generated_ = false;
};

}  // namespace PentaZen
