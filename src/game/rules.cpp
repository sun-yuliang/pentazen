#include "game/board.h"

namespace PentaZen {

Outcome Board::outcome() const noexcept {
    if (count(Color::Black, C5))
        return Outcome::BlackWin;
    if (count(Color::White, C5))
        return Outcome::WhiteWin;
    if (stoneCount_ == BOARD_CELLS)
        return Outcome::Draw;
    if (sideToMove_ == Color::White && black_foul())
        return Outcome::WhiteWin;
    return Outcome::Ongoing;
}

ForcedOutcome Board::forced_outcome() const noexcept {
    const Outcome result = outcome();
    if (result != Outcome::Ongoing)
        return {result, 0};

    if (count(sideToMove_, F4) || count(sideToMove_, B4))
        return {win_for(sideToMove_), 1};

    // An open four or two independent fours cannot both be blocked.
    const Color opponent = other_side();
    if (count(opponent, F4) || count(opponent, B4) >= 2)
        return {win_for(opponent), 2};

    if (count(sideToMove_, F3) && !count(opponent, B4))
        return {win_for(sideToMove_), 3};
    return {};
}

bool Board::black_foul() const noexcept {
    constexpr Color BLACK = Color::Black;
    if (rule_ != Rule::Renju || count(BLACK, C5))
        return false;
    return count(BLACK, C6) || change(BLACK, F4) + change(BLACK, B4) >= 2
        || current().side(BLACK).newThrees >= 2;
}

bool Board::is_foul(Move move) {
    if (rule_ != Rule::Renju || !is_empty(move))
        return false;

    const Color saved = sideToMove_;
    sideToMove_       = Color::Black;
    do_move(move);
    const bool foul = black_foul();
    undo_move();
    sideToMove_ = saved;
    return foul;
}

}  // namespace PentaZen
