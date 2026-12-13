#pragma once

#include "core/types.h"

namespace PentaZen {

enum NodeType {
    NonPV,
    PV
};
using Pv                 = std::array<Move, STACK_SIZE>;
using CounterMoveHistory = std::array<Move, MOVE_CAPACITY>;

struct SearchFrame {
    Pv*  pv = nullptr;
    Move killers[2]{};
    void update_killers(Move m) {
        if (killers[0] != m)
        {
            killers[1] = killers[0];
            killers[0] = m;
        }
    }
};

using SearchStack = std::array<SearchFrame, STACK_SIZE>;
struct RootResult {
    Score score = SCORE_NONE;
    Depth depth = DEPTH_ZERO;
    Pv    pv{};
};

void search_init();

}  // namespace PentaZen
