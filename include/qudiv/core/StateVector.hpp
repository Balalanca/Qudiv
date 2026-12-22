#pragma once
#include <qudiv/core/QuantumRegister.hpp>
#include <complex>

namespace qudiv {

class StateVector {
public:
    using Amplitude = std::complex<double>;
    static constexpr double normalization_tolerance = 1e-12;

    explicit StateVector(const QuantumRegister& reg);
    StateVector(const QuantumRegister& reg, const std::vector<Amplitude>& values);
    StateVector(const StateVector&) = default;
    StateVector(StateVector&&) noexcept = default;
    StateVector& operator=(StateVector other) noexcept;

    const QuantumRegister& getRegister() const noexcept { return reg_; }
    std::size_t size() const noexcept { return data_.size(); }
    const Amplitude& amplitude(std::size_t i) const { return data_.at(i); }
    std::span<const Amplitude> amplitudes() const noexcept { return data_; }
    double norm_squared() const noexcept;

    void assign_amplitudes(); // Reset to the all-zero basis ket.
    void assign_amplitudes(std::span<const Amplitude> values);

private:
    QuantumRegister reg_;
    std::vector<Amplitude> data_;

    friend class XGate;
    friend class ZGate;
    friend class FGate;
    friend class DiagonalGate;
    friend class MatrixGate;
    friend class CSUMGate;
    friend class ControlledPhaseGate;
    friend class SwapGate;
    std::span<Amplitude> writable() noexcept { return data_; }
};

} // namespace qudiv
