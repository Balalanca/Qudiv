#include <qudiv/gates/ZGate.hpp>
#include "local.hpp"
#include "power.hpp"
#include <cmath>
#include <numbers>

namespace qudiv {

std::unique_ptr<Gate> ZGate::adjoint() const {
    auto result = std::make_unique<ZGate>(*this);
    result->inverse_ = !inverse_;
    return result;
}

void ZGate::apply_kernel(StateVector& state) const {
    auto values = state.writable();
    const auto target = targets().front();
    const auto dimension = state.getRegister().dimension(target);
    const auto shift = detail::residue(power_, dimension, inverse_);
    if (shift == 0) return;
    const double angle = 2.0 * std::numbers::pi / static_cast<double>(dimension);
    detail::for_each_slice(state.getRegister(), target, [&](auto start, auto step, auto d) {
        // Accumulate j * shift modulo d without multiplying large indices.
        auto exponent = shift;
        for (std::size_t j = 1; j < d; ++j) {
            values[start + j * step] *= std::polar(1.0, angle * static_cast<double>(exponent));
            exponent = detail::add_mod(exponent, shift, d);
        }
    });
}

} // namespace qudiv
