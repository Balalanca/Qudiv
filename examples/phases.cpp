#include <qudiv/gates/DiagonalGate.hpp>
#include <qudiv/gates/FGate.hpp>
#include <iostream>
#include <cmath>
#include <numbers>

int main() {
    using namespace qudiv;
    StateVector state(QuantumRegister({3}));
    FGate(0).apply(state);
    DiagonalGate(0,{0.0, std::numbers::pi/2, -0.3}).apply(state);
    for (auto z : state.amplitudes()) std::cout << z << '\n';
    return std::abs(state.amplitude(1).imag() - 1/std::sqrt(3.0)) < 1e-12 ? 0 : 1;
}
