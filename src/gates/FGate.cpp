#include <qudiv/gates/FGate.hpp>
#include "local.hpp"
#include <cmath>
#include "roots.hpp"
#include "power.hpp"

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
    const double scale = 1.0 / std::sqrt(static_cast<double>(dimension));
    if (dimension == 2) {
        detail::for_each_slice(state.getRegister(), target, [&](auto start, auto step, auto) {
            const auto a = values[start], b = values[start+step];
            values[start] = scale*(a+b);
            values[start+step] = scale*(a-b);
        });
        return;
    }
    const auto roots = detail::roots(dimension,inverse_);
    std::vector<StateVector::Amplitude> outputs(dimension);
    detail::for_each_slice(state.getRegister(), target, [&](auto start, auto step, auto d) {
        for (std::size_t k = 0; k < d; ++k) {
            auto sum = values[start];
            auto exponent = k;
            for (std::size_t j = 1; j < d; ++j) {
                sum += values[start+j*step] * roots[exponent];
                exponent = detail::add_mod(exponent,k,d);
            }
            outputs[k] = scale*sum;
        }
        for (std::size_t k = 0; k < d; ++k)
            values[start+k*step] = outputs[k];
    });
}

} // namespace qudiv
