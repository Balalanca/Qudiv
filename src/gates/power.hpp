#pragma once
#include <cstddef>
#include <cstdint>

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

} // namespace qudiv::detail
