/*      _____                __    ______
 *     / ___ \              / /   /___  /
 *    / /__/ /___  ____  __/ /_______/ /    ____  ____
 *   / _____/ __ \/ __ \/_   _/ __  / /    / __ \/ __ \
 *  / /    /  ___/ / / / / /_/ /_/ / /____/  ___/ / / /
 * /_/     \____/_/ /_/ /___/\__,_/______/\____/_/ /_/
 *
 * PentaZen, a Gomoku/Renju playing engine developed by Sun Yuliang.
 */

#pragma once

#include <chrono>

typedef std::chrono::milliseconds::rep TimePoint;    // a value in ms

static_assert(sizeof(TimePoint) == sizeof(int64_t), "TimePoint should be 64 bits");

inline TimePoint now() 
{
    return std::chrono::duration_cast<std::chrono::milliseconds>
          (std::chrono::steady_clock::now().time_since_epoch()).count();
}

class TimeManagement {

public:
    TimeManagement();
    void reset();
    TimePoint elapsed();

private:
    TimePoint startTime;
};

inline TimeManagement::TimeManagement()
{
    reset();
}

inline void TimeManagement::reset()
{
    startTime = now();
}

inline TimePoint TimeManagement::elapsed()
{
    return now() - startTime;
}
