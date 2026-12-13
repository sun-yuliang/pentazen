#include "eval/patterns.h"

#include <stdexcept>

#ifdef _WIN32
    #ifndef NOMINMAX
        #define NOMINMAX
    #endif
    #include <windows.h>
#else
extern "C" const unsigned char pentazen_patterns[];
extern "C" const unsigned char pentazen_patterns_end[];
#endif

namespace PentaZen {

// Use the executable's read-only mapping directly. No working-directory
// convention, text parsing or second copy of the 20x20 table is necessary.
Patterns::Patterns() {
#ifdef _WIN32
    const auto  resource = FindResourceW(nullptr, MAKEINTRESOURCEW(101), MAKEINTRESOURCEW(10));
    const auto  bytes    = SizeofResource(nullptr, resource);
    const auto* data     = LockResource(LoadResource(nullptr, resource));
#else
    const auto* data = pentazen_patterns;
    const auto  bytes =
        reinterpret_cast<uintptr_t>(pentazen_patterns_end) - reinterpret_cast<uintptr_t>(data);
#endif
    constexpr size_t count = ROW_COUNT * TABLE_COUNT;
    if (!data || bytes != count * sizeof(PatternRow))
        throw std::runtime_error("invalid embedded pattern table");
    rows_ = {reinterpret_cast<const PatternRow*>(data), count};
}

}  // namespace PentaZen
