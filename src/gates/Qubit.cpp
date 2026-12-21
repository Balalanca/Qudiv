#include <qudiv/gates/Qubit.hpp>
#include <cmath>
#include <numbers>
#include <stdexcept>

namespace qudiv::qubit {
namespace {
double half_angle(double theta) {
    if (!std::isfinite(theta)) throw std::invalid_argument("Nonfinite rotation");
    return theta / 2.0;
}
} // namespace

MatrixGate y(std::size_t target) {
    return {target, 2, {0.0, {0,-1}, {0,1}, 0.0}};
}

MatrixGate h(std::size_t target) {
    const double v = 1.0 / std::numbers::sqrt2;
    return {target, 2, {v, v, v, -v}};
}

DiagonalGate s(std::size_t target) {
    return phase(target, std::numbers::pi / 2);
}

DiagonalGate t(std::size_t target) {
    return phase(target, std::numbers::pi / 4);
}

DiagonalGate phase(std::size_t target, double theta) {
    return {target, {0.0, theta}};
}

MatrixGate rx(std::size_t target, double theta) {
    const auto a = half_angle(theta);
    const double c = std::cos(a);
    const std::complex<double> b{0, -std::sin(a)};
    return {target, 2, {c, b, b, c}};
}

MatrixGate ry(std::size_t target, double theta) {
    const auto a = half_angle(theta);
    const double c = std::cos(a), b = std::sin(a);
    return {target, 2, {c, -b, b, c}};
}

DiagonalGate rz(std::size_t target, double theta) {
    const auto a = half_angle(theta);
    return {target, {-a, a}};
}

} // namespace qudiv::qubit
