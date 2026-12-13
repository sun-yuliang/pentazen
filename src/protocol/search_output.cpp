#include "protocol/search_output.h"

#include "search/worker_pool.h"

#include <algorithm>
#include <ostream>

namespace PentaZen::Protocol {

void print_move(std::ostream& out, Move move) {
    if (!move.valid())
        out << "SWAP" << std::endl;
    else
        out << move.x() << ',' << move.y() << std::endl;
}

void print_report(std::ostream& out, const SearchReport& report, bool analysis, bool experimental) {
    const auto& result = report.result;
    if (analysis)
    {
        const Move move = result.pv.first();
        out << "MESSAGE REALTIME BEST " << move.x() << ',' << move.y() << '\n';
    }
    out << "MESSAGE dep " << result.depth << '-' << report.maxPly << " ev ";
    if (result.score > SCORE_WIN_THRESHOLD)
        out << "+v" << SCORE_WIN - result.score;
    else if (result.score < -SCORE_WIN_THRESHOLD)
        out << "-v" << SCORE_WIN + result.score;
    else
        out << result.score;

    const auto elapsed = std::max<Millis>(1, report.elapsed);
    out << " nd " << report.nodes << " tm " << elapsed << " sp " << report.nodes / elapsed;
    if (analysis || experimental)
    {
        out << " pv";
        for (const Move move : result.pv.moves())
            out << ' ' << move;
    }
    out << std::endl;
}

}  // namespace PentaZen::Protocol
