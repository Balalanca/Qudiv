#include <qudiv/core/StateVector.hpp>
#include <iostream>

int main() {
    const qudiv::QuantumRegister qubit({2});
    const qudiv::StateVector state(qubit, {{0.6, 0}, {0, 0.8}});
    for (auto z : state.amplitudes()) std::cout << z << '\n';
    return std::abs(state.norm_squared() - 1.0) < 1e-12 ? 0 : 1;
}
