#include <qudiv/Analysis.hpp>
#include <qudiv/Protocols.hpp>
#include <cmath>
#include <iostream>

int main() {
    qudiv::Engine rng(2026);
    qudiv::StateVector input(qudiv::QuantumRegister({3}),{0.5,{0,0.5},-std::sqrt(0.5)});
    const auto shot = qudiv::protocols::teleport(input,rng);
    const double f = qudiv::fidelity(input,shot.receiver);
    std::cout << "Alice measured " << shot.classical[0] << ' ' << shot.classical[1]
              << ", Bob's fidelity = " << f << '\n';
    return std::abs(f-1) < 1e-12 ? 0 : 1;
}
