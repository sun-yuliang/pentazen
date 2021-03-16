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
#include <iostream>
#include <mutex>

// Avoid conflicts with std::max and std::min in VS
#undef max
#undef min

enum SyncCout { IO_LOCK,
                IO_UNLOCK };

#define sync_cout std::cout << IO_LOCK
#define sync_endl std::endl \
                      << IO_UNLOCK

// Serialize access to std::cout to avoid multiple threads writing at the same time
inline std::ostream &operator<<(std::ostream &os, SyncCout sc) {
    static std::mutex mtx;

    if (sc == IO_LOCK)
        mtx.lock();

    if (sc == IO_UNLOCK)
        mtx.unlock();

    return os;
}

typedef std::chrono::milliseconds::rep TimePoint; // a value in ms

static_assert(sizeof(TimePoint) == sizeof(int64_t), "TimePoint should be 64 bits");

inline TimePoint now() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

// TimeManagement class for time management
class TimeManagement {
public:
    TimeManagement() {
        reset();
    }

    void reset() {
        startTime = now();
    }
    TimePoint elapsed() {
        return now() - startTime;
    }

private:
    TimePoint startTime;
};

// xorshift64star Pseudo-Random Number Generator
// This class is based on original code written and dedicated
// to the public domain by Sebastiano Vigna (2014).
// It has the following characteristics:
// - Outputs 64-bit numbers
// - Passes Dieharder and SmallCrush test batteries
// - Does not require warm-up, no zeroland to escape
// - Internal state is a single 64-bit integer
// - Period is 2^64 - 1
// - Speed: 1.60 ns/call (Core i7 @3.40GHz)
// For further analysis see
//     <http://vigna.di.unimi.it/ftp/papers/xorshift.pdf>
class PRNG {
    uint64_t s;

    uint64_t rand64() {
        s ^= s >> 12, s ^= s << 25, s ^= s >> 27;
        return s * 2685821657736338717LL;
    }

public:
    PRNG(uint64_t seed)
        : s(seed) {
        assert(seed);
    }
    template <typename T>
    T rand() {
        return T(rand64());
    }
};
