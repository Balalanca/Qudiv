#pragma once
#include <qudiv/gates/Gate.hpp>
#include <optional>

namespace qudiv {

class MatrixGate final : public Gate {
public:
    static constexpr double unitarity_tolerance = 1e-12;
    // Row-major entries U[output * dimension + input].
    MatrixGate(std::size_t target, std::size_t dimension,
               const std::vector<StateVector::Amplitude>& entries);
    // The first listed target is the most significant joint digit.
    MatrixGate(std::vector<std::size_t> ordered, std::size_t dimension,
               const std::vector<StateVector::Amplitude>& entries);
    MatrixGate controlled_by(std::size_t control, std::size_t value) const;
    std::unique_ptr<Gate> adjoint() const override;

private:
    MatrixGate(const MatrixGate& operation, std::size_t control, std::size_t value);
    std::optional<std::size_t> condition_;
    std::size_t dimension_;
    std::shared_ptr<const std::vector<StateVector::Amplitude>> entries_;
    bool inverse_ = false;
    void validate_dimensions(const QuantumRegister& reg) const override;
    void apply_kernel(StateVector& state) const override;
};

} // namespace qudiv
