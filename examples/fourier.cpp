#include <qudiv/gates/FGate.hpp>
#include <cmath>
#include <iostream>

int main() {
    qudiv::StateVector state(qudiv::QuantumRegister({3}));
    qudiv::FGate(0).apply(state);
    for (auto z : state.amplitudes()) {
        std::cout << z << '\n';
        if (std::abs(z - 1.0 / std::sqrt(3.0)) > 1e-12) return 1;
    }
}
