#pragma once
#include <memory>
#include <qudiv/core/StateVector.hpp>

namespace qudiv {

class Gate {
public:
    virtual ~Gate() = default;
    std::span<const std::size_t> targets() const noexcept { return targets_; }
    [[nodiscard]] virtual std::unique_ptr<Gate> adjoint() const = 0;
    virtual bool is_unitary() const noexcept { return true; }
    void validate(const QuantumRegister& reg) const;
    void apply(StateVector& state) const;

protected:
    explicit Gate(std::vector<std::size_t> targets);
    Gate(const Gate&) = default;
    Gate& operator=(const Gate&) = default;

private:
    std::vector<std::size_t> targets_;
    virtual void validate_dimensions(const QuantumRegister&) const {}
    virtual void apply_kernel(StateVector& state) const = 0;
};

} // namespace qudiv
