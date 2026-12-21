#include <qudiv/gates/FGate.hpp>
#include <qudiv/gates/XGate.hpp>
#include <iostream>
#include <cmath>
#include <numbers>

int main() {
    using namespace qudiv;
    StateVector state(QuantumRegister({3}));
    XGate(0).apply(state);
    const FGate f(0);
    f.apply(state);
    for (auto z : state.amplitudes()) std::cout << z << '\n';
    f.adjoint()->apply(state);
    return std::abs(state.amplitude(1) - 1.0) < 1e-12 ? 0 : 1;
}
