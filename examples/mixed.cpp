#include <qudiv/gates/XGate.hpp>
#include <iostream>

int main() {
    const qudiv::QuantumRegister reg({2, 3, 4});
    qudiv::StateVector state(reg);
    qudiv::XGate(1).apply(state);
    std::cout << "Amplitude of |0,1,0> = " << state.amplitude(4) << '\n';
    return state.amplitude(4) == 1.0 ? 0 : 1;
}
