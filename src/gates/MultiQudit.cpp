#include <qudiv/gates/MultiQudit.hpp>
#include "local.hpp"
#include "power.hpp"
#include <numbers>
#include <stdexcept>
#include <utility>

namespace qudiv {

CSUMGate CSUMGate::mixed(std::size_t control, std::size_t target) {
    CSUMGate gate(control, target);
    gate.mixed_ = true;
    return gate;
}

std::unique_ptr<Gate> CSUMGate::adjoint() const {
    auto result = std::make_unique<CSUMGate>(*this);
    result->inverse_ = !inverse_;
    return result;
}

void CSUMGate::validate_dimensions(const QuantumRegister& reg) const {
    const auto c = targets()[0], t = targets()[1];
    if (!mixed_ && reg.dimension(c) != reg.dimension(t))
        throw std::invalid_argument("CSUM requires equal dimensions");
}

void CSUMGate::apply_kernel(StateVector& state) const {
    const auto& reg = state.getRegister();
    const auto c = targets()[0], t = targets()[1];
    auto values = state.writable();
    detail::for_each_slice(reg, t, [&](auto start, auto step, auto d) {
        const auto a = reg.coordinate(start,c) % d;
        detail::rotate_slice(values, start, step, d, inverse_ && a ? d-a : a);
    });
}

std::unique_ptr<Gate> ControlledPhaseGate::adjoint() const {
    auto result = std::make_unique<ControlledPhaseGate>(*this);
    result->inverse_ = !inverse_;
    return result;
}

void ControlledPhaseGate::apply_kernel(StateVector& state) const {
    const auto& reg = state.getRegister();
    const auto c = targets()[0], t = targets()[1];
    auto values = state.writable();
    const double angle = (inverse_ ? -2.0 : 2.0) * std::numbers::pi
                       / static_cast<double>(reg.dimension(t));
    detail::for_each_slice(reg, t, [&](auto start, auto step, auto d) {
        const auto a = reg.coordinate(start,c);
        // a*b < d_control*d_target, bounded by the validated register size.
        for (std::size_t b = 1; b < d; ++b)
            values[start + b*step] *= std::polar(1.0, angle * static_cast<double>((a*b)%d));
    });
}

std::unique_ptr<Gate> SwapGate::adjoint() const {
    return std::make_unique<SwapGate>(*this);
}

void SwapGate::validate_dimensions(const QuantumRegister& reg) const {
    const auto x = targets()[0], y = targets()[1];
    if (reg.dimension(x) != reg.dimension(y))
        throw std::invalid_argument("SWAP requires equal dimensions");
}

void SwapGate::apply_kernel(StateVector& state) const {
    const auto& reg = state.getRegister();
    const auto x = targets()[0], y = targets()[1];
    auto values = state.writable();
    for (std::size_t p = 0; p < values.size(); ++p) {
        const auto a = reg.coordinate(p,x), b = reg.coordinate(p,y);
        if (a < b) {
            const auto other = p - (b-a)*reg.stride(y) + (b-a)*reg.stride(x);
            std::swap(values[p], values[other]);
        }
    }
}

} // namespace qudiv
