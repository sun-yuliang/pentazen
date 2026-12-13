#pragma once

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <limits>

namespace PentaZen {

using Millis                           = std::int64_t;
inline constexpr Millis UNLIMITED_TIME = std::numeric_limits<std::int32_t>::max();

struct TimeLimits {
    Millis turn      = 5000;
    Millis match     = UNLIMITED_TIME;
    Millis remaining = UNLIMITED_TIME;
};

/// Only the coordinator adjusts the budget. Helpers read the published
/// deadline and measure elapsed time against the same steady clock.
class TurnClock {
public:
    void start(const TimeLimits& limits) noexcept {
        start_             = Clock::now();
        const auto reserve = std::min(limits.match, limits.remaining) - 10000;
        const auto limit =
            std::max<Millis>(1, std::min({limits.turn, limits.match, limits.remaining}));
        const auto budget = [reserve, limit](int divisor) {
            return std::min(limit, std::max<Millis>(50, std::min(reserve / divisor, limit) - 50));
        };
        minimum_ = budget(18);
        maximum_ = budget(6);
        current_ = maximum_;
    }

    [[nodiscard]] Millis adjust(bool changed, int depth) noexcept {
        if (changed)
            current_ = maximum_;
        else if (depth >= 7)
            current_ =
                std::max(minimum_, static_cast<Millis>(static_cast<double>(current_) * 0.97));
        return current_;
    }

    [[nodiscard]] Millis budget() const noexcept { return current_; }
    [[nodiscard]] Millis elapsed() const noexcept {
        return std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now() - start_).count();
    }

private:
    using Clock = std::chrono::steady_clock;
    Clock::time_point start_{};
    Millis            minimum_ = 0;
    Millis            maximum_ = 0;
    Millis            current_ = 0;
};

}  // namespace PentaZen
