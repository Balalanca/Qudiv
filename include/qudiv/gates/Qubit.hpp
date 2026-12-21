#pragma once
#include <qudiv/gates/DiagonalGate.hpp>
#include <qudiv/gates/MatrixGate.hpp>

// Factories return ordinary local gates with fixed dimension two.
namespace qudiv::qubit {

MatrixGate y(std::size_t target);
MatrixGate h(std::size_t target);
DiagonalGate s(std::size_t target);
DiagonalGate t(std::size_t target);
DiagonalGate phase(std::size_t target, double theta);
MatrixGate rx(std::size_t target, double theta);
MatrixGate ry(std::size_t target, double theta);
DiagonalGate rz(std::size_t target, double theta);

} // namespace qudiv::qubit
