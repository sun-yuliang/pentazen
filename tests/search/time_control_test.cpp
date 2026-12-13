#include "search/time_control.h"
#include "test.h"

namespace PentaZen::Tests {

void clock_budget() {
    TurnClock timer;
    timer.start({1000, 120000, 120000});
    PENTAZEN_CHECK(timer.budget() == 950);
    timer.start({30000, 120000, 120000});
    const auto initial = timer.budget();
    PENTAZEN_CHECK(timer.adjust(false, 6) == initial);
    PENTAZEN_CHECK(timer.adjust(false, 7) < initial);
    PENTAZEN_CHECK(timer.adjust(true, 8) == initial);
    timer.start({20, 100, 5});
    PENTAZEN_CHECK(timer.budget() <= 5);
    timer.start({1000, 7, 500});
    PENTAZEN_CHECK(timer.budget() <= 7);
    timer.start({});
    PENTAZEN_CHECK(timer.budget() <= 5000);
}

}  // namespace PentaZen::Tests
