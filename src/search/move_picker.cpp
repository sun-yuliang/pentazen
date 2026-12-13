#include "search/move_picker.h"

namespace PentaZen {

MovePicker::MovePicker(Board& board, Move cached, Depth depth, const Move* history, Move counter) :
    position(board),
    ply(depth),
    counterMove(counter) {
    position.prepare_candidates();
    if (cached != MOVE_NONE && position.candidates[position.stoneCount].contains(cached))
        moves_.insert(cached);
    if (history)
        std::copy_n(history, 2, killers);
}

Score MovePicker::score_of(Move m) const {
    Score score = position.move_score(m);
    int   dist[4];

    for (auto i = 0; i != 4; ++i)
        dist[i] = position.stoneCount >= i + 1 ? distance_between(m, position.last_move(i + 1)) : 0;

    // Multiply distant weight
    if (dist[0] > 4 && dist[1] > 4 && dist[2] > 4 && dist[3] > 4)
        score *= 0.25;
    else if (dist[0] > 4 && dist[1] > 4)
        score *= 0.5;

    // Add killer move and counter move bonus
    score +=
        (m == killers[0] || m == killers[1] || m == counterMove) ? BONUS_REFUTATION : SCORE_ZERO;

    return score;
}

// The outcome is known but the protocol still needs a legal move.
ScoredMove MovePicker::forced_move() {
    int offset = 0;
    position.forced_outcome(offset);
    assert(offset > 0);
    const auto& candidates = position.candidates[position.stoneCount];
    if (position.count(position.sideToMove, F4) || position.count(position.sideToMove, B4))
        for (Move move : candidates)
            if (position.created(position.sideToMove, move, C5))
                return {move, SCORE_WIN - offset};

    // Neither end of an open four saves us, but we still have to play.
    // The effect table has no loss bit for F4, so measure a temporary block.
    if (position.count(position.opponent, F4))
    {
        for (Move move : candidates)
        {
            position.do_move(move);
            const bool blocks = position.change(position.sideToMove, F4) < 0;
            position.undo_move();
            if (blocks)
                return {move, -SCORE_WIN + offset};
        }
    }
    if (position.count(position.opponent, B4) >= 2)
        return {position.block_four(), -SCORE_WIN + offset};

    for (const auto& three : position.openThrees[position.stoneCount])
        if (three.piece == position.sideToMove)
            return {three.attacks[0], SCORE_WIN - offset};

    assert(false && "a forced outcome must have a corresponding move");
    return {next_move().move, SCORE_ZERO};
}

void MovePicker::generate() {
    const auto& candidates = position.candidates[position.stoneCount];
    if (position.count(position.opponent, B4))
    {
        moves_.insert(position.block_four());
    }
    else if (position.count(position.opponent, F3))
    {
        // A counter-threat can also force the opponent to respond.
        for (const auto& three : position.openThrees[position.stoneCount])
            for (const Move m : three.defenses)
                if (m != MOVE_NONE)
                    moves_.insert(m, score_of(m) + BONUS_F3D);
        for (const Move m : candidates)
            if (position.created(position.sideToMove, m, B4))
                moves_.insert(m, score_of(m));
    }
    else if (ply < 2 && position.stoneCount < 5)
    {
        // Widen only the first two plies of an opening search.
        for (Move stone : position.history())
            for (int delta : OPENING_NEIGHBORS)
            {
                Move m = stone + delta;
                if (position.is_empty(m) && !moves_.contains(m))
                    moves_.insert(m, score_of(m));
            }
    }
    else
    {
        for (Move m : candidates)
            moves_.insert(m, score_of(m));
    }
    assert(moves_.size());
}

void MovePicker::consider_four(Move move) {
    if (!position.is_empty(move))
        return;
    const Piece us    = position.sideToMove;
    const int   fours = position.created(us, move, B4);
    if (fours
        && (fours >= 2 || position.created(us, move, F3) || position.created(us, move, B3)
            || position.vcf_lines(us, move)))
        moves_.insert(move, position.move_score(move));
}

void MovePicker::generate_vcf(bool root) {
    generated = true;
    if (position.count(position.opponent, B4))
    {
        // An obligatory block must itself create a four to keep the chain alive.
        const Move m = position.block_four();
        if (position.created(position.sideToMove, m, F4)
            || position.created(position.sideToMove, m, B4))
            moves_.insert(m);
    }
    else if (root)
    {
        for (Move m : position.candidates[position.stoneCount])
            consider_four(m);
    }
    else
    {
        for (int delta : FOUR_RAYS)
            consider_four(position.last_move(2) + delta);
    }
}

ScoredMove MovePicker::next_move() {
    if (!generated && picked == size())
    {
        generate();
        generated = true;
    }
    if (picked == size())
        return {MOVE_NONE, SCORE_NONE};
    auto first = moves_.begin() + picked++;
    std::iter_swap(first, std::max_element(first, moves_.end()));
    return *first;
}

}  // namespace PentaZen
