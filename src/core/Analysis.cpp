#include <qudiv/Analysis.hpp>
#include <qudiv/circuit/QuantumCircuit.hpp>
#include <Eigen/Eigenvalues>
#include <Eigen/SVD>
#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace qudiv {
namespace {
using Complex = StateVector::Amplitude;
using Matrix = Eigen::MatrixXcd;
using Index = Eigen::Index;

void validate(const StateVector& state) {
    const auto norm = state.norm_squared();
    if (!std::isfinite(norm) || std::abs(norm - 1) > StateVector::normalization_tolerance)
        throw std::invalid_argument("Expected normalized state");
}

void check_tolerance(double tolerance) {
    if (!std::isfinite(tolerance) || tolerance < 0)
        throw std::invalid_argument("Invalid tolerance");
}

Wires complement(const QuantumRegister& reg, const Wires& wires) {
    std::vector<bool> used(reg.size());
    for (auto wire : wires) {
        if (used.at(wire)) throw std::invalid_argument("Repeated wire");
        used[wire] = true;
    }
    Wires other;
    for (std::size_t i = 0; i < reg.size(); ++i)
        if (!used[i]) other.push_back(i);
    return other;
}

// Expand each local basis index into its contribution to the original flat index.
Wires offsets(const QuantumRegister& reg, const Wires& wires) {
    Wires result{0};
    for (auto wire : wires) {
        Wires next;
        next.reserve(result.size() * reg.dimension(wire));
        for (auto base : result)
            for (std::size_t j = 0; j < reg.dimension(wire); ++j)
                next.push_back(base + j * reg.stride(wire));
        result.swap(next);
    }
    return result;
}

Matrix reshape(const StateVector& state, const Wires& left) {
    validate(state);
    const auto& reg = state.getRegister();
    const auto cols = offsets(reg, complement(reg, left));
    const auto rows = offsets(reg, left);
    Matrix result(static_cast<Index>(rows.size()), static_cast<Index>(cols.size()));
    for (std::size_t i = 0; i < rows.size(); ++i)
        for (std::size_t j = 0; j < cols.size(); ++j)
            result(static_cast<Index>(i), static_cast<Index>(j)) = state.amplitude(rows[i]+cols[j]);
    return result;
}

double entropy_term(double p) {
    return p > 0 ? -p * std::log2(p) : 0;
}
} // namespace

StateVector basis(const QuantumRegister& reg, const std::vector<std::size_t>& digits) {
    const auto index = reg.flat_index(digits);
    std::vector<Complex> data(reg.total_dimension());
    data.at(index) = 1;
    return StateVector(reg, data);
}

StateVector bell(std::size_t d, std::size_t phase, std::size_t shift) {
    QuantumCircuit circuit({d,d});
    if (phase >= d || shift >= d) throw std::out_of_range("Bell label");
    return circuit.f(0).csum(0,1).z(0,static_cast<std::int64_t>(phase))
        .x(1,static_cast<std::int64_t>(shift)).run();
}

StateVector ghz(std::size_t parties, std::size_t d) {
    if (parties < 2) throw std::invalid_argument("GHZ needs at least two parties");
    if (parties >= std::numeric_limits<std::size_t>::digits)
        throw std::overflow_error("GHZ dimension exceeds size_t");
    QuantumCircuit circuit(Wires(parties,d));
    circuit.f(0);
    for (std::size_t i = 1; i < parties; ++i) circuit.csum(0,i);
    return circuit.run();
}

Complex inner_product(const StateVector& a, const StateVector& b) {
    if (a.getRegister() != b.getRegister()) throw std::invalid_argument("Shape mismatch");
    validate(a);
    validate(b);
    Complex sum{}, correction{};
    for (std::size_t i = 0; i < a.size(); ++i) {
        const auto term = std::conj(a.amplitude(i)) * b.amplitude(i) - correction;
        const auto next = sum + term;
        correction = (next - sum) - term;
        sum = next;
    }
    return sum;
}

double overlap(const StateVector& a, const StateVector& b) {
    return std::abs(inner_product(a,b));
}

double fidelity(const StateVector& a, const StateVector& b) {
    return std::norm(inner_product(a,b));
}

bool equivalent(const StateVector& a, const StateVector& b, double tolerance) {
    check_tolerance(tolerance);
    if (a.getRegister() != b.getRegister()) return false;
    const auto dot = inner_product(a,b);
    const auto phase = dot == Complex{} ? Complex{1} : dot / std::abs(dot);
    double distance = 0;
    for (std::size_t i = 0; i < a.size(); ++i)
        distance = std::hypot(distance, std::abs(b.amplitude(i) - phase*a.amplitude(i)));
    return distance <= tolerance;
}

DensityMatrix::DensityMatrix(std::size_t size) : size_(size) {
    if (size > data_.max_size()/size) throw std::length_error("Density matrix too large");
    data_.resize(size*size);
}

Complex DensityMatrix::operator()(std::size_t row, std::size_t col) const {
    if (row >= size_ || col >= size_) throw std::out_of_range("Density index");
    return data_.at(row*size_ + col);
}

DensityMatrix reduced_density(const StateVector& state, const Wires& keep) {
    const auto m = reshape(state, keep);
    DensityMatrix rho(static_cast<std::size_t>(m.rows()));
    using RowMatrix = Eigen::Matrix<Complex,Eigen::Dynamic,Eigen::Dynamic,Eigen::RowMajor>;
    Eigen::Map<RowMatrix> out(rho.data_.data(), m.rows(), m.rows());
    out.noalias() = m * m.adjoint();
    return rho;
}

DensityMatrix partial_trace(const StateVector& state, const Wires& discard) {
    return reduced_density(state, complement(state.getRegister(), discard));
}

DensityMatrix density(const StateVector& state) {
    return partial_trace(state, {});
}

std::vector<double> DensityMatrix::eigenvalues() const {
    if (data_.empty()) throw std::logic_error("Empty density matrix");
    const auto n = static_cast<Index>(size_);
    using RowMatrix = Eigen::Matrix<Complex,Eigen::Dynamic,Eigen::Dynamic,Eigen::RowMajor>;
    Eigen::SelfAdjointEigenSolver<Matrix> solver(
        Eigen::Map<const RowMatrix>(data_.data(), n, n), Eigen::EigenvaluesOnly);
    if (solver.info() != Eigen::Success) throw std::runtime_error("Spectrum failed");
    const auto& values = solver.eigenvalues();
    return {values.data(), values.data()+n};
}

double von_neumann_entropy(const DensityMatrix& rho) {
    double bits = 0;
    for (double p : rho.eigenvalues()) {
        if (!std::isfinite(p) || p < -1e-12 || p > 1+1e-12)
            throw std::runtime_error("Invalid density spectrum");
        bits += entropy_term(std::clamp(p,0.0,1.0));
    }
    return bits;
}

Schmidt schmidt(const StateVector& state, const Wires& left) {
    if (left.empty() || left.size() >= state.getRegister().size())
        throw std::invalid_argument("Expected two nonempty partitions");
    const auto m = reshape(state,left);
    Eigen::JacobiSVD<Matrix> svd(m, Eigen::ComputeThinU | Eigen::ComputeThinV);
    if (svd.info() != Eigen::Success) throw std::runtime_error("SVD failed");
    Schmidt result;
    for (Index i = 0; i < svd.singularValues().size(); ++i) {
        result.coefficients.push_back(svd.singularValues()[i]);
        const auto u = svd.matrixU().col(i);
        const Eigen::VectorXcd v = svd.matrixV().col(i).conjugate();
        result.left.emplace_back(u.data(), u.data()+u.size());
        result.right.emplace_back(v.data(), v.data()+v.size());
    }
    return result;
}

std::size_t Schmidt::rank(double tolerance) const {
    check_tolerance(tolerance);
    return static_cast<std::size_t>(std::count_if(coefficients.begin(), coefficients.end(),
        [tolerance](double s) { return s > tolerance; }));
}

double entanglement_entropy(const StateVector& state, const Wires& left) {
    const auto decomposition = schmidt(state,left);
    double bits = 0;
    for (double s : decomposition.coefficients) bits += entropy_term(std::min(1.0,s*s));
    return bits;
}
} // namespace qudiv
