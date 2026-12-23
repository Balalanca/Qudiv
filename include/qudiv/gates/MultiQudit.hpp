#pragma once
#include <qudiv/gates/Gate.hpp>

namespace qudiv {

// Equal dimensions by default. mixed() explicitly chooses target-radix addition.
class CSUMGate final : public Gate {
public:
    CSUMGate(std::size_t control, std::size_t target) : Gate({control, target}) {}
    static CSUMGate mixed(std::size_t control, std::size_t target);
    std::unique_ptr<Gate> adjoint() const override;

private:
    void validate_dimensions(const QuantumRegister& reg) const override;
    bool mixed_ = false;
    bool inverse_ = false;
    void apply_kernel(StateVector& state) const override;
};

// Multiply |a,b> by exp(2 pi i a b / d_target).
class ControlledPhaseGate final : public Gate {
public:
    ControlledPhaseGate(std::size_t control, std::size_t target) : Gate({control, target}) {}
    std::unique_ptr<Gate> adjoint() const override;

private:
    bool inverse_ = false;
    void apply_kernel(StateVector& state) const override;
};

class SwapGate final : public Gate {
public:
    SwapGate(std::size_t first, std::size_t second) : Gate({first, second}) {}
    std::unique_ptr<Gate> adjoint() const override;

private:
    void validate_dimensions(const QuantumRegister& reg) const override;
    void apply_kernel(StateVector& state) const override;
};

} // namespace qudiv
