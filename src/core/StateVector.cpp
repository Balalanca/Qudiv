#include <qudiv/core/StateVector.hpp>
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <utility>

namespace qudiv {
namespace {
using Amplitude = StateVector::Amplitude;

std::size_t checked_size(const QuantumRegister& reg) {
    if (reg.size() == 0) throw std::invalid_argument("Empty register");
    if (reg.total_dimension() > std::vector<Amplitude>().max_size())
        throw std::length_error("State exceeds vector capacity");
    return reg.total_dimension();
}

// Compensated summation retains small probabilities in a long tail.
double squared_length(std::span<const Amplitude> values) noexcept {
    double sum = 0.0, correction = 0.0;
    for (auto z : values) {
        const double term = std::norm(z) - correction;
        const double next = sum + term;
        correction = (next - sum) - term;
        sum = next;
    }
    return sum;
}
} // namespace

StateVector::StateVector(const QuantumRegister& reg)
    : reg_(reg), data_(checked_size(reg)) {
    data_.front() = 1.0;
}

StateVector::StateVector(const QuantumRegister& reg, const std::vector<Amplitude>& values)
    : reg_(reg) {
    assign_amplitudes(values);
}

StateVector& StateVector::operator=(StateVector other) noexcept {
    std::swap(reg_, other.reg_);
    data_.swap(other.data_);
    return *this;
}

void StateVector::assign_amplitudes() {
    if (data_.empty()) throw std::logic_error("No state storage");
    std::fill(data_.begin(), data_.end(), Amplitude{});
    data_.front() = 1.0;
}

void StateVector::assign_amplitudes(std::span<const Amplitude> values) {
    if (values.size() != checked_size(reg_))
        throw std::invalid_argument("Incorrect amplitude count");
    for (auto z : values) {
        if (!std::isfinite(z.real()) || !std::isfinite(z.imag()))
            throw std::invalid_argument("Nonfinite amplitude");
    }
    const double norm = squared_length(values);
    if (!std::isfinite(norm) || std::abs(norm - 1.0) > normalization_tolerance)
        throw std::invalid_argument("Invalid squared norm");

    // Copy before replacing so callers can even pass this state's own view.
    std::vector<Amplitude>(values.begin(), values.end()).swap(data_);
}

double StateVector::norm_squared() const noexcept {
    return squared_length(data_);
}
} // namespace qudiv
