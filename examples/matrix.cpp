#include <qudiv/gates/MatrixGate.hpp>
#include <iostream>
#include <cmath>
#include <numbers>

int main() {
    using namespace qudiv;
    StateVector state(QuantumRegister({3}));
    // Columns map |0> to i|1>, |1> to |2>, and |2> to |0>.
    const MatrixGate u(0, 3, {
        0.0,   0.0, 1.0,
        {0,1}, 0.0, 0.0,
        0.0,   1.0, 0.0
    });
    u.apply(state);
    std::cout << state.amplitude(1) << '\n';
    return state.amplitude(1) == std::complex<double>{0,1} ? 0 : 1;
}
