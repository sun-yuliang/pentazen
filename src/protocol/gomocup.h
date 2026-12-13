#pragma once

#include <iosfwd>

namespace PentaZen {

/// Serve one Gomocup session until END or EOF, flushing each completed reply.
void run_protocol(std::istream& input, std::ostream& output);

}  // namespace PentaZen
