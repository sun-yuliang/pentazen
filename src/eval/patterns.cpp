#include "eval/patterns.h"

#include <cstddef>
#include <cstdint>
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

Patterns::Patterns() {
#ifdef _WIN32
    const auto resource = FindResourceW(nullptr, MAKEINTRESOURCEW(101), MAKEINTRESOURCEW(10));
    if (!resource)
        throw std::runtime_error("missing embedded pattern table");
    const auto  bytes = SizeofResource(nullptr, resource);
    const auto* data  = LockResource(LoadResource(nullptr, resource));
#else
    const auto* data  = pentazen_patterns;
    const auto  bytes = reinterpret_cast<std::uintptr_t>(pentazen_patterns_end)
                      - reinterpret_cast<std::uintptr_t>(data);
#endif
    constexpr std::size_t count = ROW_COUNT * TABLE_COUNT;
    if (!data || bytes != count * sizeof(PatternRow)
        || reinterpret_cast<std::uintptr_t>(data) % alignof(PatternRow) != 0)
        throw std::runtime_error("invalid embedded pattern table");
    rows_ = {reinterpret_cast<const PatternRow*>(data), count};
}

}  // namespace PentaZen
