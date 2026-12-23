#include <qudiv/circuit/QuantumCircuit.hpp>
#include <cmath>
#include <iostream>

int main() {
    qudiv::QuantumCircuit circuit({3,3});
    circuit.f(0).csum(0,1);
    const auto pair = circuit.run();
    std::cout << "Operations " << circuit.size() << ", depth " << circuit.depth() << '\n';
    for (std::size_t k = 0; k < pair.size(); ++k) {
        const double expected = k % 4 == 0 ? 1/std::sqrt(3.0) : 0;
        if (std::abs(pair.amplitude(k)-expected) > 1e-12) return 1;
        if (expected != 0) std::cout << k << " -> " << pair.amplitude(k) << '\n';
    }
    const auto restored = circuit.inverse().run(pair);
    return std::abs(restored.amplitude(0)-1.0) < 1e-12 ? 0 : 1;
}
