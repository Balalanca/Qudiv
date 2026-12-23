#include <qudiv/gates/MatrixGate.hpp>
#include "local.hpp"
#include <cmath>
#include <limits>
#include <stdexcept>
#include <utility>

namespace qudiv {

using Amplitude = StateVector::Amplitude;

MatrixGate::MatrixGate(std::size_t target, std::size_t d, const std::vector<Amplitude>& u)
    : MatrixGate(std::vector<std::size_t>{target}, d, u) {}

MatrixGate::MatrixGate(std::vector<std::size_t> ordered, std::size_t d,
                       const std::vector<Amplitude>& u)
    : Gate(std::move(ordered)), dimension_(d) {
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

namespace {
std::vector<std::size_t> prepend_control(std::size_t control, std::span<const std::size_t> ordered) {
    std::vector<std::size_t> result{control};
    result.insert(result.end(), ordered.begin(), ordered.end());
    return result;
}
} // namespace

MatrixGate::MatrixGate(const MatrixGate& gate, std::size_t control, std::size_t value)
    : Gate(prepend_control(control, gate.targets())), condition_(value),
      dimension_(gate.dimension_), entries_(gate.entries_), inverse_(gate.inverse_) {}

MatrixGate MatrixGate::controlled_by(std::size_t control, std::size_t value) const {
    if (condition_) throw std::invalid_argument("Only one control is supported");
    return MatrixGate(*this, control, value);
}

std::unique_ptr<Gate> MatrixGate::adjoint() const {
    auto result = std::make_unique<MatrixGate>(*this);
    result->inverse_ = !inverse_;
    return result;
}

void MatrixGate::validate_dimensions(const QuantumRegister& reg) const {
    const auto ordered = targets().subspan(condition_ ? 1u : 0u);
    if (condition_ && *condition_ >= reg.dimension(targets().front()))
        throw std::out_of_range("Control value outside local basis");

    // Distinct valid targets imply this product is bounded by the register size.
    std::size_t d = 1;
    for (auto target : ordered) d *= reg.dimension(target);
    if (!entries_ || d != dimension_)
        throw std::invalid_argument("Matrix dimension must match ordered targets");
}

void MatrixGate::apply_kernel(StateVector& state) const {
    const auto ordered = targets().subspan(condition_ ? 1u : 0u);
    const auto d = dimension_;
    const auto& reg = state.getRegister();

    auto values = state.writable();
    const auto& u = *entries_;
    std::vector<Amplitude> output(d);
    auto transform = [&](auto position) {
        for (std::size_t k = 0; k < d; ++k) {
            Amplitude sum{};
            for (std::size_t j = 0; j < d; ++j) {
                const auto entry = inverse_ ? std::conj(u[j*d+k]) : u[k*d+j];
                sum += entry * values[position(j)];
            }
            output[k] = sum;
        }
        for (std::size_t k = 0; k < d; ++k) values[position(k)] = output[k];
    };

    auto active = [&](std::size_t start) {
        return !condition_ || reg.coordinate(start, targets().front()) == *condition_;
    };
    if (ordered.size() == 1) {
        detail::for_each_slice(reg, ordered.front(), [&](auto start, auto step, auto) {
            if (active(start)) transform([&](std::size_t j) { return start + j*step; });
        });
        return;
    }

    // Decode joint column numbers once into offsets in the physical register.
    std::vector<std::size_t> offsets(d);
    for (std::size_t j = 0; j < d; ++j) {
        auto remaining = j;
        for (auto it = ordered.rbegin(); it != ordered.rend(); ++it) {
            const auto radix = reg.dimension(*it);
            offsets[j] += (remaining % radix) * reg.stride(*it);
            remaining /= radix;
        }
    }

    // Each spectator tuple appears exactly once with all target digits zero.
    for (std::size_t start = 0; start < values.size(); ++start) {
        if (!active(start)) continue;
        bool base = true;
        for (auto t : ordered) {
            if (reg.coordinate(start,t) != 0) {
                base = false;
                break;
            }
        }
        if (base) transform([&](std::size_t j) { return start + offsets[j]; });
    }
}

} // namespace qudiv
