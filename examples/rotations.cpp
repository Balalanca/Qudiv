#include <qudiv/gates/Qubit.hpp>
#include <iostream>
#include <cmath>
#include <numbers>

int main() {
    using namespace qudiv;
    StateVector state(QuantumRegister({2}));
    qubit::ry(0,std::numbers::pi/2).apply(state);
    qubit::rz(0,std::numbers::pi/2).apply(state);
    qubit::rx(0,std::numbers::pi/2).apply(state);
    std::cout << "Final |1> probability = " << std::norm(state.amplitude(1)) << '\n';
    return std::abs(state.amplitude(1)) < 1e-12 ? 0 : 1;
}
