#include <qudiv/gates/ZGate.hpp>
#include "local.hpp"
#include <cmath>
#include <numbers>

namespace qudiv {

void ZGate::apply_kernel(StateVector& state) const {
    auto values = state.writable();
    const auto target = targets().front();
    detail::for_each_slice(state.getRegister(), target, [&](auto start, auto step, auto d) {
        const double angle = 2.0 * std::numbers::pi / static_cast<double>(d);
        for (std::size_t j = 1; j < d; ++j)
            values[start + j * step] *= std::polar(1.0, angle * static_cast<double>(j));
    });
}

} // namespace qudiv
