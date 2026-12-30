#pragma once
#include <cmath>
#include <complex>
#include <numbers>
#include <vector>

namespace qudiv::detail {

// One table per application, shared by every slice. No mutable gate cache.
inline std::vector<std::complex<double>> roots(std::size_t d, bool inverse) {
    std::vector<std::complex<double>> table(d);
    const double angle = (inverse ? -2.0 : 2.0)*std::numbers::pi/static_cast<double>(d);
    table[0] = 1;
    for (std::size_t j = 1; j <= (d-1)/2; ++j) {
        table[j] = std::polar(1.0,angle*static_cast<double>(j));
        table[d-j] = std::conj(table[j]);
    }
    if (d%2 == 0) table[d/2] = -1;
    return table;
}

} // namespace qudiv::detail
