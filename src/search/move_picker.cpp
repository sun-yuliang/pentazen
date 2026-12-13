#include "search/move_picker.h"

#include "game/geometry.h"

#include <algorithm>
#include <cassert>

namespace PentaZen {
namespace {

constexpr Score REFUTATION_BONUS    = 1536;
constexpr Score THREE_DEFENSE_BONUS = 1024;

}  // namespace

MovePicker::MovePicker(Board& board, int ply, MoveHints hints) noexcept :
    board_(board),
    candidates_(board.candidates()),
    ply_(ply),
    hints_(hints) {
    if (hints.cached.valid() && candidates_.contains(hints.cached))
        moves_.insert({hints.cached, SCORE_NONE});
}

Score MovePicker::score_of(Move move) const noexcept {
    Score      score   = board_.move_score(move);
    const auto distant = [&](int back) {
        return board_.size() >= back && distance_between(move, board_.last_move(back)) > 4;
    };
    if (distant(1) && distant(2))
        score /= distant(3) && distant(4) ? 4 : 2;

    if (move == hints_.killers[0] || move == hints_.killers[1] || move == hints_.counter)
        score += REFUTATION_BONUS;
    return score;
}

ScoredMove MovePicker::forced_move(ForcedOutcome result) {
    assert(result.distance > 0);
    const Color us   = board_.side_to_move();
    const Color them = board_.other_side();
    const Score win  = SCORE_WIN - result.distance;
    if (board_.count(us, F4) || board_.count(us, B4))
    {
        for (const Move move : candidates_.moves())
            if (board_.created(us, move, C5))
                return {move, win};
    }

    // F4 has no loss bit. Probe a temporary block to locate a legal end
    // even though the other end still wins for the opponent.
    if (board_.count(them, F4))
    {
        for (const Move move : candidates_.moves())
        {
            const ScopedMove probe(board_, move);
            if (board_.change(them, F4) < 0)
                return {move, -win};
        }
    }
    if (board_.count(them, B4) >= 2)
        return {board_.block_four(), -win};

    for (const auto& three : board_.open_threes())
        if (three.color == us)
            return {three.attacks.front(), win};

    assert(false && "a forced outcome must have a corresponding move");
    return {next_move().move, 0};
}

void MovePicker::generate() noexcept {
    const Color opponent = board_.other_side();
    if (board_.count(opponent, B4))
    {
        moves_.insert({board_.block_four(), SCORE_NONE});
    }
    else if (board_.count(opponent, F3))
    {
        // Besides direct blocks, a counter-four forces the opponent to reply.
        for (const auto& three : board_.open_threes())
        {
            for (const Move move : three.defenses)
                if (move.valid())
                    moves_.insert({move, score_of(move) + THREE_DEFENSE_BONUS});
        }
        for (const Move move : candidates_.moves())
            if (board_.created(board_.side_to_move(), move, B4))
                moves_.insert({move, score_of(move)});
    }
    else if (ply_ < 2 && board_.size() < 5)
    {
        for (const Move stone : board_.history())
        {
            for (const int delta : OPENING_NEIGHBORS)
            {
                const Move move = stone.offset(delta);
                if (board_.is_empty(move) && !moves_.contains(move))
                    moves_.insert({move, score_of(move)});
            }
        }
    }
    else
    {
        for (const Move move : candidates_.moves())
            moves_.insert({move, score_of(move)});
    }
    assert(moves_.size() > 0);
}

void MovePicker::consider_four(Move move) noexcept {
    if (!board_.is_empty(move))
        return;
    const Color us    = board_.side_to_move();
    const int   fours = board_.created(us, move, B4);
    if (fours
        && (fours >= 2 || board_.created(us, move, F3) || board_.created(us, move, B3)
            || board_.vcf_lines(us, move)))
        moves_.insert({move, board_.move_score(move)});
}

void MovePicker::generate_vcf(bool root) noexcept {
    assert(!generated_ && picked_ == 0);
    generated_ = true;
    if (board_.count(board_.other_side(), B4))
    {
        // A mandatory block must itself create a four to keep the chain alive.
        const Move  move = board_.block_four();
        const Color us   = board_.side_to_move();
        if (board_.created(us, move, F4) || board_.created(us, move, B4))
            moves_.insert({move, SCORE_NONE});
    }
    else if (root)
    {
        for (const Move move : candidates_.moves())
            consider_four(move);
    }
    else
    {
        for (const int delta : FOUR_RAYS)
            consider_four(board_.last_move(2).offset(delta));
    }
}

ScoredMove MovePicker::next_move() noexcept {
    if (!generated_ && picked_ == size())
    {
        generate();
        generated_ = true;
    }
    if (picked_ == size())
        return {{}, SCORE_NONE};

    const auto remaining = moves_.moves().subspan(picked_++);
    std::iter_swap(remaining.begin(), std::max_element(remaining.begin(), remaining.end()));
    return remaining.front();
}

}  // namespace PentaZen
