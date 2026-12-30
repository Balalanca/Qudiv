#include <qudiv/gates/ZGate.hpp>
#include "local.hpp"
#include "power.hpp"
#include <cmath>
#include "roots.hpp"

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
    if (dimension == 2) {
        detail::for_each_slice(state.getRegister(), target, [&](auto start, auto step, auto) {
            values[start+step] = -values[start+step];
        });
        return;
    }
    const auto roots = detail::roots(dimension,false);
    const auto step = state.getRegister().stride(target);
    // Each run of step consecutive amplitudes shares the same digit.
    for (std::size_t base = 0; base < values.size(); base += dimension*step) {
        auto exponent = shift;
        for (std::size_t j = 1; j < dimension; ++j) {
            const auto factor = roots[exponent];
            for (auto& value : values.subspan(base+j*step,step)) value *= factor;
            exponent = detail::add_mod(exponent,shift,dimension);
        }
    }
}

} // namespace qudiv
