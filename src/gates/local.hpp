#pragma once
#include <qudiv/core/QuantumRegister.hpp>

namespace qudiv::detail {

// Each slice varies just the target digit. The remaining digits stay fixed.
template<class Function>
void for_each_slice(const QuantumRegister& reg, std::size_t target, Function visit) {
    const auto d = reg.dimension(target);
    const auto step = reg.stride(target);
    for (std::size_t block = 0; block < reg.total_dimension(); block += d * step)
        for (std::size_t offset = 0; offset < step; ++offset)
            visit(block + offset, step, d);
}

} // namespace qudiv::detail
