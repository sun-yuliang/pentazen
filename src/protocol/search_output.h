#pragma once

#include "core/types.h"

#include <iosfwd>

namespace PentaZen {

struct SearchReport;

namespace Protocol {

void print_report(std::ostream& out, const SearchReport& report, bool analysis, bool experimental);
void print_move(std::ostream& out, Move move);

}  // namespace Protocol
}  // namespace PentaZen
