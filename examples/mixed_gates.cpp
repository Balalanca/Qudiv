#include <qudiv/gates/Qubit.hpp>
#include <qudiv/gates/XGate.hpp>
#include <qudiv/gates/DiagonalGate.hpp>
#include <iostream>
#include <cmath>
#include <numbers>

int main() {
    using namespace qudiv;
    StateVector state(QuantumRegister({2,3,4}));
    qubit::h(0).apply(state);
    XGate(1,-1).apply(state);
    XGate(2,2).apply(state);
    DiagonalGate(2,{0,0,std::numbers::pi,0}).apply(state);
    // Only |0,2,2> and |1,2,2> are occupied.
    for (auto index : {10u,22u}) {
        const auto z = state.amplitude(index);
        std::cout << index << " -> " << z << '\n';
        if (std::abs(z + 1/std::sqrt(2.0)) > 1e-12) return 1;
    }
}
