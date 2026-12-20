#include <qudiv/gates/XGate.hpp>
#include <array>
#include <iostream>

int main() {
    const qudiv::QuantumRegister reg({2, 3, 4});
    qudiv::StateVector state(reg);
    qudiv::XGate(1).apply(state);
    const auto index = reg.flat_index(std::array<std::size_t,3>{0,1,0});
    std::cout << "Amplitude of |0,1,0> = " << state.amplitude(index) << '\n';
    return state.amplitude(index) == 1.0 ? 0 : 1;
}
