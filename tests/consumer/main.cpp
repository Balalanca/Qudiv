#include <qudiv/gates/XGate.hpp>
#include <qudiv/gates/FGate.hpp>
#include <qudiv/gates/FGate.hpp>

int main() {
    qudiv::StateVector state(qudiv::QuantumRegister({3,2}));
    qudiv::XGate(0).apply(state);
    qudiv::FGate(1).apply(state);
    return std::abs(std::norm(state.amplitude(3)) - 0.5) < 1e-12 ? 0 : 1;
}
