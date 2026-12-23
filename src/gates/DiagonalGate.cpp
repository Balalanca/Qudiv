#include <qudiv/gates/DiagonalGate.hpp>
#include "local.hpp"
#include <cmath>
#include <stdexcept>

namespace qudiv {

DiagonalGate::DiagonalGate(std::size_t target, const std::vector<double>& phases)
    : Gate({target}) {
    if (phases.size() < 2) throw std::invalid_argument("Need at least two phases");
    auto data = std::make_shared<std::vector<StateVector::Amplitude>>();
    data->reserve(phases.size());
    for (double theta : phases) {
        if (!std::isfinite(theta)) throw std::invalid_argument("Nonfinite phase");
        data->push_back(std::polar(1.0, theta));
    }
    entries_ = data;
}

std::unique_ptr<Gate> DiagonalGate::adjoint() const {
    auto result = std::make_unique<DiagonalGate>(*this);
    result->inverse_ = !inverse_;
    return result;
}

void DiagonalGate::validate_dimensions(const QuantumRegister& reg) const {
    const auto target = targets().front();
    if (!entries_ || reg.dimension(target) != entries_->size())
        throw std::invalid_argument("Phase count must equal target dimension");
}

void DiagonalGate::apply_kernel(StateVector& state) const {
    const auto target = targets().front();
    auto values = state.writable();
    detail::for_each_slice(state.getRegister(), target, [&](auto start, auto step, auto d) {
        for (std::size_t j = 0; j < d; ++j) {
            const auto entry = (*entries_)[j];
            values[start + j * step] *= inverse_ ? std::conj(entry) : entry;
        }
    });
}

} // namespace qudiv
