#include <qudiv/gates/FGate.hpp>
#include <qudiv/gates/MultiQudit.hpp>
#include <cmath>
#include <iostream>

int main() {
    // Entangle the outer qutrits and leave the middle qubit at zero.
    qudiv::StateVector state(qudiv::QuantumRegister({3,2,3}));
    qudiv::FGate(0).apply(state);
    const qudiv::CSUMGate sum(0,2);
    sum.apply(state);
    for (std::size_t a = 0; a < 3; ++a) {
        const auto z = state.amplitude(7*a);
        std::cout << '|' << a << ",0," << a << "> " << z << '\n';
        if (std::abs(z - 1/std::sqrt(3.0)) > 1e-12) return 1;
    }
    sum.adjoint()->apply(state);
    qudiv::FGate(0).adjoint()->apply(state);
    return std::abs(state.amplitude(0)-1.0) < 1e-12 ? 0 : 1;
}
