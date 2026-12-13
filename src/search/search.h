#pragma once

#include "game/board.h"
#include "search/search_types.h"

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>

namespace PentaZen {

class WorkerPool;

/// One worker owns a board and persistent move-ordering history. Only the
/// counters are read by other workers while an iteration is in progress.
class SearchWorker {
public:
    SearchWorker(WorkerPool& pool, std::size_t index);
    [[nodiscard]] Board& board() noexcept { return board_; }
    [[nodiscard]] int max_ply() const noexcept { return maxPly_.load(std::memory_order_relaxed); }
    [[nodiscard]] std::uint64_t nodes() const noexcept {
        return nodes_.load(std::memory_order_relaxed);
    }

    void clear_history() noexcept;
    void reset_search() noexcept;
    void search();

private:
    struct Window {
        Score alpha;
        Score beta;
    };

    struct Node {
        int  ply;
        int  depth;
        bool cautious;
    };

    void                visit(int ply) noexcept;
    void                update_history(int ply, Move move) noexcept;
    [[nodiscard]] Score forced_score(int ply) const noexcept;

    template<bool Principal>
    Score alpha_beta(Window window, Node node, PrincipalVariation& pv);
    template<bool Principal>
    Score
    search_child(Window window, Node parent, int childDepth, int number, PrincipalVariation& pv);
    Score vcf(int depth, int ply, bool root, PrincipalVariation* pv);

    WorkerPool&                                  pool_;
    std::size_t                                  index_;
    Board                                        board_;
    std::atomic<int>                             maxPly_{0};
    std::atomic<std::uint64_t>                   nodes_{0};
    std::array<std::array<Move, 2>, MAX_PLY + 2> killers_{};
    std::array<Move, PADDED_CELLS>               counterMoves_{};
    RootResult                                   previous_;
};

}  // namespace PentaZen
