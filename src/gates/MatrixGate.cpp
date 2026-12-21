#include <qudiv/gates/MatrixGate.hpp>
#include "local.hpp"
#include <cmath>
#include <limits>
#include <stdexcept>

namespace qudiv {

using Amplitude = StateVector::Amplitude;

MatrixGate::MatrixGate(std::size_t target, std::size_t d, const std::vector<Amplitude>& u)
    : Gate({target}), dimension_(d) {
    if (d < 2 || d > std::numeric_limits<std::size_t>::max() / d || u.size() != d*d)
        throw std::invalid_argument("Expected a square local matrix of dimension >= 2");
    for (auto z : u)
        if (!std::isfinite(z.real()) || !std::isfinite(z.imag()))
            throw std::invalid_argument("Nonfinite matrix entry");

    // U* U is Hermitian. Check one triangle, including every column norm.
    for (std::size_t i = 0; i < d; ++i) {
        for (std::size_t j = i; j < d; ++j) {
            Amplitude dot{};
            for (std::size_t k = 0; k < d; ++k)
                dot += std::conj(u[k*d + i]) * u[k*d + j];
            const double error = std::abs(dot - (i == j ? 1.0 : 0.0));
            if (!std::isfinite(error) || error > unitarity_tolerance)
                throw std::invalid_argument("Matrix columns must be orthonormal");
        }
    }
    entries_ = std::make_shared<const std::vector<Amplitude>>(u);
}

std::unique_ptr<Gate> MatrixGate::adjoint() const {
    auto result = std::make_unique<MatrixGate>(*this);
    result->inverse_ = !inverse_;
    return result;
}

void MatrixGate::apply_kernel(StateVector& state) const {
    const auto target = targets().front();
    if (!entries_ || state.getRegister().dimension(target) != dimension_)
        throw std::invalid_argument("Matrix dimension must match target");

    auto values = state.writable();
    const auto& u = *entries_;
    std::vector<Amplitude> output(dimension_);
    detail::for_each_slice(state.getRegister(), target, [&](auto start, auto step, auto d) {
        for (std::size_t k = 0; k < d; ++k) {
            Amplitude sum{};
            for (std::size_t j = 0; j < d; ++j) {
                const auto entry = inverse_ ? std::conj(u[j*d+k]) : u[k*d+j];
                sum += entry * values[start + j * step];
            }
            output[k] = sum;
        }
        for (std::size_t k = 0; k < d; ++k)
            values[start + k * step] = output[k];
    });
}

} // namespace qudiv
