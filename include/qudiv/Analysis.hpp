#pragma once
#include <qudiv/core/StateVector.hpp>

namespace qudiv {

using Wires = std::vector<std::size_t>;
StateVector basis(const QuantumRegister& reg, const std::vector<std::size_t>& digits);
StateVector bell(std::size_t d = 2, std::size_t phase = 0, std::size_t shift = 0);
StateVector ghz(std::size_t parties = 3, std::size_t d = 2);

StateVector::Amplitude inner_product(const StateVector& a, const StateVector& b);
double overlap(const StateVector& a, const StateVector& b);
double fidelity(const StateVector& a, const StateVector& b);
bool equivalent(const StateVector& a, const StateVector& b, double tolerance = 1e-12);

// Read-only, row-major density operator on the retained wires.
class DensityMatrix {
public:
    std::size_t dimension() const noexcept { return size_; }
    StateVector::Amplitude operator()(std::size_t row, std::size_t col) const;
    std::vector<double> eigenvalues() const;
private:
    explicit DensityMatrix(std::size_t size);
    std::size_t size_;
    std::vector<StateVector::Amplitude> data_;
    friend DensityMatrix reduced_density(const StateVector&, const Wires&);
};

DensityMatrix density(const StateVector& state);
DensityMatrix reduced_density(const StateVector& state, const Wires& keep);
DensityMatrix partial_trace(const StateVector& state, const Wires& discard);
double von_neumann_entropy(const DensityMatrix& rho);

struct Schmidt {
    std::vector<double> coefficients;
    // Each entry is a local ket, including the conjugation on the right.
    std::vector<std::vector<StateVector::Amplitude>> left, right;
    std::size_t rank(double tolerance = 1e-12) const;
};

Schmidt schmidt(const StateVector& state, const Wires& left = {0});
double entanglement_entropy(const StateVector& state, const Wires& left = {0});

} // namespace qudiv
