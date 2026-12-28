#include <qudiv/Measurement.hpp>
#include <qudiv/gates/DiagonalGate.hpp>
#include <qudiv/gates/FGate.hpp>
#include <cmath>
#include <iostream>
#include <numbers>

int main() {
    // One Grover iteration on a four-level system. Diffusion is F(2|0><0|-I)F†.
    using namespace qudiv;
    for (std::size_t mark = 0; mark < 4; ++mark) {
        std::vector<double> oracle(4), reflection(4,std::numbers::pi);
        oracle[mark] = std::numbers::pi;
        reflection[0] = 0;
        QuantumCircuit circuit(std::vector<std::size_t>{4});
        circuit.f(0).add(DiagonalGate(0,oracle)).add(FGate(0).adjoint())
               .add(DiagonalGate(0,reflection)).f(0);
        const double p = Distribution(circuit.run()).probabilities()[mark];
        std::cout << "Marked " << mark << ", success probability " << p << '\n';
        if (std::abs(p-1) > 1e-12) return 1;
    }
}
