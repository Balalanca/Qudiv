#include <qudiv/gates/XGate.hpp>
#include <qudiv/gates/ZGate.hpp>
#include <iostream>
#include <cmath>
#include <numbers>

int main() {
    using namespace qudiv;
    StateVector state(QuantumRegister({5}));
    XGate(0,-2).apply(state);
    ZGate(0,10).apply(state);
    std::cout << "Amplitude of |3> = " << state.amplitude(3) << '\n';
    return state.amplitude(3) == 1.0 ? 0 : 1;
}
