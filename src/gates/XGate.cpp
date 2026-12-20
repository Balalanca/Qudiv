#include <qudiv/gates/XGate.hpp>
#include "local.hpp"
#include <utility>

namespace qudiv {

void XGate::apply_kernel(StateVector& state) const {
    auto values = state.writable();
    const auto target = targets().front();
    detail::for_each_slice(state.getRegister(), target, [&](auto start, auto step, auto d) {
        for (std::size_t j = 1; j < d; ++j)
            std::swap(values[start], values[start + j * step]);
    });
}

} // namespace qudiv
