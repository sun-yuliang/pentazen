#pragma once

#include "game/board.h"

namespace PentaZen {

// Offer the cached refutation first. Generate and order the remaining
// candidates only if the search did not cut off on that move.
class MovePicker {
public:
    explicit MovePicker(Board&      board,
                        Move        cached  = MOVE_NONE,
                        Depth       ply     = DEPTH_NONE,
                        const Move* killers = nullptr,
                        Move        counter = MOVE_NONE);
    ScoredMove forced_move();
    ScoredMove next_move();
    void       generate_vcf(bool root);
    int        size() const { return moves_.size(); }

private:
    Score                score_of(Move move) const;
    void                 generate();
    void                 consider_four(Move move);
    MoveList<ScoredMove> moves_;
    Board&               position;
    int                  picked    = 0;
    bool                 generated = false;
    Depth                ply;
    Move                 killers[2]{};
    Move                 counterMove;
};

}  // namespace PentaZen
