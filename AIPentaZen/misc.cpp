/*      _____                __    ______
 *     / ___ \              / /   /___  /
 *    / /__/ /___  ____  __/ /_______/ /    ____  ____
 *   / _____/ __ \/ __ \/_   _/ __  / /    / __ \/ __ \
 *  / /    /  ___/ / / / / /_/ /_/ / /____/  ___/ / / /
 * /_/     \____/_/ /_/ /___/\__,_/______/\____/_/ /_/
 *
 * PentaZen, a Gomoku/Renju playing engine developed by Sun Yuliang.
 */

#include <algorithm>

#include "misc.h"

TimeManagement Time;

TimePoint TimeManagement::turn_time()
{
    return std::min(timeoutMatch / 100, timeoutTurn) - 50;
    // return std::max(std::min((timeLeft - 10000) / 7, timeoutTurn) - 50, TimePoint(50));
}

TimePoint TimeManagement::turn_time_max()
{
    return std::min(timeoutMatch / 100, timeoutTurn) - 50;
    // return std::max(std::min((timeLeft - 10000) / 7, timeoutTurn) - 50, TimePoint(50));
}

TimePoint TimeManagement::turn_time_min()
{
    return std::min(timeoutMatch / 100, timeoutTurn) - 50;
    // return std::max(std::min((timeLeft - 10000) / 60, timeoutTurn) - 50, TimePoint(50));
}

void TimeManagement::update_turn_time()
{
    turnTime = turn_time();
    turnTimeMax = turn_time_max();
    turnTimeMin = turn_time_min();
}
