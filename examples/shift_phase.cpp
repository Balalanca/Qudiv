#include <qudiv/gates/XGate.hpp>
#include <qudiv/gates/ZGate.hpp>
#include <iostream>

int main() {
    qudiv::StateVector state(qudiv::QuantumRegister({4}));
    qudiv::XGate(0).apply(state);
    qudiv::ZGate(0).apply(state);
    std::cout << "Amplitude of |1> after ZX = " << state.amplitude(1) << '\n';
    return std::abs(state.amplitude(1) - std::complex<double>{0, 1}) < 1e-12 ? 0 : 1;
}
