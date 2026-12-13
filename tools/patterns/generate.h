#pragma once

#include "core/types.h"

#include <iosfwd>

namespace PentaZen {

/// Write one complete table, ordered by segment length and then occupancy.
void write_patterns(std::ostream& output, Rule rule);

}  // namespace PentaZen
