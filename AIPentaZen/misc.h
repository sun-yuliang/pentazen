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

#include <cassert>
#include <chrono>

typedef std::chrono::milliseconds::rep TimePoint;    // a value in ms

static_assert(sizeof(TimePoint) == sizeof(int64_t), "TimePoint should be 64 bits");

static inline TimePoint now() 
{
    return std::chrono::duration_cast<std::chrono::milliseconds>
          (std::chrono::steady_clock::now().time_since_epoch()).count();
}

// TimeManagement class for time management
class TimeManagement {

public:
    TimeManagement() { reset(); }

    void reset() { startTime = now(); }
    TimePoint elapsed() { return now() - startTime; }

    TimePoint turn_time();
    TimePoint turn_time_max();
    TimePoint turn_time_min();
    void update_turn_time();

public:
    // Time limits from GUI
    TimePoint timeoutTurn = 2147483647;
    TimePoint timeoutMatch = 2147483647;
    TimePoint timeLeft = 2147483647;

    // Time limits for this turn
    TimePoint turnTime;
    TimePoint turnTimeMax;
    TimePoint turnTimeMin;

    // Others
    int thread_num = 1;
    bool terminate;
    bool yxprotocol;

private:
    TimePoint startTime;
};

extern TimeManagement Time;

// xorshift64star Pseudo-Random Number Generator
// This class is based on original code written and dedicated
// to the public domain by Sebastiano Vigna (2014).
// It has the following characteristics:
//
// - Outputs 64-bit numbers
// - Passes Dieharder and SmallCrush test batteries
// - Does not require warm-up, no zeroland to escape
// - Internal state is a single 64-bit integer
// - Period is 2^64 - 1
// - Speed: 1.60 ns/call (Core i7 @3.40GHz)
class PRNG {

    uint64_t s;
    uint64_t rand64()
    {
        s ^= s >> 12, s ^= s << 25, s ^= s >> 27;
        return s * 2685821657736338717LL;
    }

public:
    PRNG(uint64_t seed) : s(seed) { assert(seed); }
    template <typename T> T rand() { return T(rand64()); }
};
