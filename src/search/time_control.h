#pragma once

#include <algorithm>
#include <chrono>
#include <cstdint>

namespace PentaZen {

using Millis = int64_t;

struct TimeLimits {
    Millis turn      = 5000;
    Millis match     = 2147483647;
    Millis remaining = 2147483647;
};

class TurnClock {
public:
    void start(const TimeLimits& limits) {
        start_             = Clock::now();
        const auto reserve = std::min(limits.match, limits.remaining) - 10000;
        const auto limit =
            std::max<Millis>(1, std::min({limits.turn, limits.match, limits.remaining}));
        auto budget = [&](int divisor) {
            return std::min(limit, std::max<Millis>(50, std::min(reserve / divisor, limit) - 50));
        };
        minimum_ = budget(18);
        maximum_ = budget(6);
        current_ = maximum_;
    }

    // Only the coordinator adjusts the budget. Stable moves gradually
    // receive less time, while a change restores the full allowance.
    Millis adjust(bool changed, int depth) {
        if (changed)
            current_ = maximum_;
        else if (depth >= 7)
            current_ = std::max(minimum_, static_cast<Millis>(double(current_) * 0.97));
        return current_;
    }

    Millis budget() const { return current_; }
    Millis elapsed() const {
        return std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now() - start_).count();
    }

private:
    using Clock = std::chrono::steady_clock;
    Clock::time_point start_{};
    Millis            minimum_{}, maximum_{}, current_{};
};

}  // namespace PentaZen
