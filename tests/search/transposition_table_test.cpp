#include "search/search_types.h"
#include "search/transposition_table.h"
#include "test.h"

namespace PentaZen::Tests {

void cache() {
    TranspositionTable table(1);
    PENTAZEN_CHECK(!table.probe(0));
    table.save(0, {CENTER, 81, Bound::Exact, 10});
    const auto entry = table.probe(0);
    PENTAZEN_CHECK(entry && entry->score == 81 && entry->move == CENTER);
    table.save(0, {{}, 22, Bound::Upper, 1});
    PENTAZEN_CHECK(table.probe(0)->score == 81);
    table.save(0, {{}, 22, Bound::Exact, 1});
    PENTAZEN_CHECK(table.probe(0)->move == CENTER);
    PENTAZEN_CHECK(entry->score == 81);

    table.clear();
    // All four low keys map to one cluster. A recent deep entry survives.
    for (int i = 1; i <= 4; ++i)
    {
        table.new_search();
        table.save(i, {CENTER, i, Bound::Lower, i + 1});
    }
    PENTAZEN_CHECK(!table.probe(1));
    PENTAZEN_CHECK(table.probe(4)->bound == Bound::Lower);
    table.resize(2);
    PENTAZEN_CHECK(!table.probe(4));
    for (int i = 0; i < 64; ++i)
        table.new_search();
    table.save(5, {CENTER, 0, Bound::Exact, 1});
    PENTAZEN_CHECK(table.probe(5)->move == CENTER);
}

void cache_distance() {
    TranspositionTable table(1);
    for (const int sign : {-1, 1})
    {
        // A win three moves from this node is eight moves from the old root.
        table.save(1, {CENTER, sign * (SCORE_WIN - 8), Bound::Exact, 7}, 5);
        PENTAZEN_CHECK(table.probe(1, 2)->score == sign * (SCORE_WIN - 5));
        PENTAZEN_CHECK(table.probe(1, 6)->score == sign * (SCORE_WIN - 9));

        table.save(2, {CENTER, sign * SCORE_WIN_THRESHOLD, Bound::Exact, 7}, 5);
        PENTAZEN_CHECK(table.probe(2, 1)->score == sign * SCORE_WIN_THRESHOLD);
    }

    const TTEntry lower{CENTER, 23, Bound::Lower, 5};
    PENTAZEN_CHECK(lower.can_cutoff(5, 23));
    PENTAZEN_CHECK(!lower.can_cutoff(6, 23));
    PENTAZEN_CHECK(!lower.can_cutoff(5, 24));
    const TTEntry upper{CENTER, 23, Bound::Upper, 5};
    PENTAZEN_CHECK(upper.can_cutoff(5, 24));
    PENTAZEN_CHECK(!upper.can_cutoff(5, 23));
}

}  // namespace PentaZen::Tests
