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
    detail::for_each_slice(state.getRegister(), target, [&](auto start, auto step, auto d) {
        detail::rotate_slice(values, start, step, d, shift);
    });
}

} // namespace qudiv
