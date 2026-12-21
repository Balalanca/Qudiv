#include <qudiv/gates/FGate.hpp>
#include "local.hpp"
#include <cmath>
#include <numbers>

namespace qudiv {

std::unique_ptr<Gate> FGate::adjoint() const {
    auto result = std::make_unique<FGate>(*this);
    result->inverse_ = !inverse_;
    return result;
}

void FGate::apply_kernel(StateVector& state) const {
    auto values = state.writable();
    const auto target = targets().front();
    const auto dimension = state.getRegister().dimension(target);
    std::vector<StateVector::Amplitude> outputs(dimension);
    const double scale = 1.0 / std::sqrt(static_cast<double>(dimension));
    detail::for_each_slice(state.getRegister(), target, [&](auto start, auto step, auto d) {
        const double angle = (inverse_ ? -2.0 : 2.0) * std::numbers::pi / static_cast<double>(d);
        for (std::size_t k = 0; k < d; ++k) {
            StateVector::Amplitude sum{};
            for (std::size_t j = 0; j < d; ++j) {
                const double phase = angle * static_cast<double>(j) * static_cast<double>(k);
                sum += values[start + j * step] * std::polar(1.0, phase);
            }
            outputs[k] = scale * sum;
        }
        for (std::size_t k = 0; k < d; ++k)
            values[start + k * step] = outputs[k];
    });
}

} // namespace qudiv
