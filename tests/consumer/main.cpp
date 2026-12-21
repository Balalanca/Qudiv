#include <qudiv/gates/XGate.hpp>
#include <qudiv/gates/Qubit.hpp>
#include <qudiv/gates/IdentityGate.hpp>
#include <qudiv/gates/FGate.hpp>
#include <qudiv/gates/FGate.hpp>

int main() {
    qudiv::StateVector state(qudiv::QuantumRegister({3,2}));
    qudiv::IdentityGate(0).apply(state);
    qudiv::XGate(0,-2).apply(state);
    const auto rotation = qudiv::qubit::ry(1,0.8);
    rotation.apply(state);
    rotation.adjoint()->apply(state);
    qudiv::DiagonalGate(0,{0.0,0.2,0.4}).apply(state);
    qudiv::FGate(1).apply(state);
    return std::abs(std::norm(state.amplitude(3)) - 0.5) < 1e-12 ? 0 : 1;
}
