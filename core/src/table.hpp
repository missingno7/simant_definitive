#pragma once

#include <algorithm>

#include "simant/array.hpp"

namespace simant {

// Literal initialization for fixed tables. The array length is deduced so
// omitting a byte also changes the type and fails assignment.
template <class T, std::size_t N>
consteval Array<T, N> table(const T (&values)[N]) {
    Array<T, N> result;
    std::copy_n(values, N, result.begin());
    return result;
}

}  // namespace simant
