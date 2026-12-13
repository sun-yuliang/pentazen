#pragma once

#include "core/types.h"

#include <iosfwd>
#include <optional>
#include <string>
#include <vector>

namespace PentaZen::Protocol {

enum class BoardMode {
    Play,
    Analysis,
    Swap2,
};

[[nodiscard]] std::string         keyword(std::istream& line);
[[nodiscard]] bool                finished(std::istream& line);
[[nodiscard]] std::optional<Move> coordinate(std::istream& line);

/// Consume the entire payload through DONE, even after malformed input.
/// Return a replayable move sequence only after checking all owners and points.
[[nodiscard]] std::optional<std::vector<Move>> read_board(std::istream& input, BoardMode mode);

}  // namespace PentaZen::Protocol
