#pragma once

#include <array>

namespace PentaZen {

// Fill nested arrays without pointer arithmetic across subobjects.
template<typename T, int Size, int... Sizes>
struct Array : std::array<Array<T, Sizes...>, Size> {
    void fill(const T& value) {
        for (auto& element : *this)
            element.fill(value);
    }
};

template<typename T, int Size>
struct Array<T, Size> : std::array<T, Size> {};

}  // namespace PentaZen
