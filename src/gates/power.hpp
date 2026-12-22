#pragma once
#include <cstddef>
#include <cstdint>
#include <numeric>
#include <span>
#include <utility>

namespace qudiv::detail {

// Reduce before inversion. Unsigned subtraction also handles INT64_MIN.
inline std::size_t residue(std::int64_t power, std::size_t d, bool adjoint) {
    const auto bits = static_cast<std::uint64_t>(power);
    const auto magnitude = power < 0 ? std::uint64_t{0} - bits : bits;
    const auto r = static_cast<std::size_t>(magnitude % d);
    return (power < 0) != adjoint && r != 0 ? d - r : r;
}

inline std::size_t add_mod(std::size_t a, std::size_t b, std::size_t d) {
    return a >= d - b ? a - (d - b) : a + b;
}

// Move each disjoint cycle of a strided permutation forward by shift.
template<class T>
void rotate_slice(std::span<T> values, std::size_t start, std::size_t step,
                  std::size_t d, std::size_t shift) {
    if (shift == 0) return;
    const auto cycles = std::gcd(d, shift);
    for (std::size_t first = 0; first < cycles; ++first) {
        auto carry = values[start + first * step];
        auto j = first;
        do {
            j = add_mod(j, shift, d);
            std::swap(carry, values[start + j * step]);
        } while (j != first);
    }
}

} // namespace qudiv::detail
