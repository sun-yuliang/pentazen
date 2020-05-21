/*      _____                __    ______
 *     / ___ \              / /   /___  /
 *    / /__/ /___  ____  __/ /_______/ /    ____  ____
 *   / _____/ __ \/ __ \/_   _/ __  / /    / __ \/ __ \
 *  / /    /  ___/ / / / / /_/ /_/ / /____/  ___/ / / /
 * /_/     \____/_/ /_/ /___/\__,_/______/\____/_/ /_/
 *
 * PentaZen, a Gomoku/Renju playing engine developed by Sun Yuliang.
 */

#include "thread.h"

// Thread::clear_history() clears histories, usually before a new game
void Thread::clear_history()
{
    for (auto &i : ss)
    {
        i.pv = nullptr;
        i.killers[0] = i.killers[1] = MOVE_NONE;
    }
    counterMove.fill(MOVE_NONE);
}

// Thread::update_history() updates history info
void Thread::update_history(Move m)
{
    ss[ply].update_killers(m);

    if (bd.pieceCnt >= 1)
        counterMove[bd.last_move(1)] = m;
}

TimePoint Thread::time_for_turn()
{
    return leftTime > matchTime * 0.1 ? std::min(matchTime / 60, turnTime) - 50
                                      : leftTime / ((MOVE_SIZE - bd.pieceCnt) / 2 + 10);

    // return std::max(std::min((leftTime - 10000) / 7, turnTime) - 50, TimePoint(50));
}

TimePoint Thread::time_for_turn_max()
{
    return leftTime > matchTime * 0.1 ? std::min(matchTime / 60, turnTime) - 50
                                      : leftTime / ((MOVE_SIZE - bd.pieceCnt) / 2 + 10);

    // return std::max(std::min((leftTime - 10000) / 7, turnTime) - 50, TimePoint(50));
}

TimePoint Thread::time_for_turn_min()
{
    return leftTime > matchTime * 0.1 ? std::min(matchTime / 60, turnTime) - 50
                                      : leftTime / ((MOVE_SIZE - bd.pieceCnt) / 2 + 10);

    // return std::max(std::min((leftTime - 10000) / 60, turnTime) - 50, TimePoint(50));
}
