#include "search/move_picker.h"
#include "search/search.h"
#include "search/worker_pool.h"

namespace PentaZen {

// A continuous-four search follows the same attacker through pairs of
// moves. Only the initial node was already counted by alpha-beta.
Score SearchWorker::vcf(int depth, int ply, bool root, PrincipalVariation* pv) {
    if (pool_.stopping_)
        return 0;
    if (!root)
    {
        visit(ply);
        if (const Score score = forced_score(ply); score != SCORE_NONE)
            return score;
    }
    if (depth <= 0 || ply >= MAX_PLY)
        return 0;

    MovePicker moves(board_);
    moves.generate_vcf(root);
    const Color        attacker = board_.side_to_move();
    int                searched = 0;
    PrincipalVariation childPv;
    while (root || searched < 2)
    {
        const Move threat = moves.next_move().move;
        if (!threat.valid())
            break;

        const ScopedMove attack(board_, threat);
        const auto [result, distance] = board_.forced_outcome();
        if (result != Outcome::Ongoing)
        {
            // A refuted threat does not consume one of the two continuations.
            if (result != win_for(attacker))
                continue;
            if (pv)
                pv->set(threat);
            return SCORE_WIN - ply - distance;
        }

        ++searched;
        const Move       block = board_.block_four();
        const ScopedMove defense(board_, block);
        childPv.clear();
        const Score score = vcf(depth - 2, ply + 2, false, pv ? &childPv : nullptr);
        if (score > SCORE_WIN_THRESHOLD)
        {
            if (pv)
                pv->prepend(threat, childPv, block);
            return score;
        }
    }
    return -SCORE_INF;
}

}  // namespace PentaZen
