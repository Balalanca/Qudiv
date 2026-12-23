#pragma once
#include <qudiv/gates/Gate.hpp>

namespace qudiv {

class DiagonalGate final : public Gate {
public:
    // One finite angle in radians per local basis state.
    DiagonalGate(std::size_t target, const std::vector<double>& phases);
    std::unique_ptr<Gate> adjoint() const override;

private:
    std::shared_ptr<const std::vector<StateVector::Amplitude>> entries_;
    bool inverse_ = false;
    void validate_dimensions(const QuantumRegister& reg) const override;
    void apply_kernel(StateVector& state) const override;
};

} // namespace qudiv
