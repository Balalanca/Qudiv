#pragma once
#include <qudiv/gates/Gate.hpp>

namespace qudiv {

class MatrixGate final : public Gate {
public:
    static constexpr double unitarity_tolerance = 1e-12;
    // Row-major entries U[output * dimension + input].
    MatrixGate(std::size_t target, std::size_t dimension,
               const std::vector<StateVector::Amplitude>& entries);
    std::unique_ptr<Gate> adjoint() const override;

private:
    std::size_t dimension_;
    std::shared_ptr<const std::vector<StateVector::Amplitude>> entries_;
    bool inverse_ = false;
    void apply_kernel(StateVector& state) const override;
};

} // namespace qudiv
