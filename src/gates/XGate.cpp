#include <qudiv/gates/XGate.hpp>
#include "local.hpp"
#include "power.hpp"
#include <numeric>
#include <utility>

namespace qudiv {

std::unique_ptr<Gate> XGate::adjoint() const {
    auto result = std::make_unique<XGate>(*this);
    result->inverse_ = !inverse_;
    return result;
}

void XGate::apply_kernel(StateVector& state) const {
    auto values = state.writable();
    const auto target = targets().front();
    const auto dimension = state.getRegister().dimension(target);
    const auto shift = detail::residue(power_, dimension, inverse_);
    if (shift == 0) return;
    // Each permutation cycle moves its values forward by shift.
    const auto cycles = std::gcd(dimension, shift);
    detail::for_each_slice(state.getRegister(), target, [&](auto start, auto step, auto d) {
        for (std::size_t first = 0; first < cycles; ++first) {
            auto carry = values[start + first * step];
            auto j = first;
            do {
                j = detail::add_mod(j, shift, d);
                std::swap(carry, values[start + j * step]);
            } while (j != first);
        }
    });
}

} // namespace qudiv
