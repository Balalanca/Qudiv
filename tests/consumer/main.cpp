#include <qudiv/Protocols.hpp>
#include <qudiv/Analysis.hpp>
#include <qudiv/gates/XGate.hpp>
#include <qudiv/gates/Qubit.hpp>
#include <qudiv/gates/IdentityGate.hpp>
#include <qudiv/gates/FGate.hpp>
#include <qudiv/gates/MultiQudit.hpp>

int main() {
    qudiv::StateVector state(qudiv::QuantumRegister({3,2}));
    qudiv::IdentityGate(0).apply(state);
    qudiv::XGate(0,-2).apply(state);
    const auto rotation = qudiv::qubit::ry(1,0.8);
    rotation.apply(state);
    rotation.adjoint()->apply(state);
    qudiv::DiagonalGate(0,{0.0,0.2,0.4}).apply(state);
    qudiv::QuantumCircuit circuit(state.getRegister());
    circuit.add(qudiv::CSUMGate::mixed(0,1)).add(qudiv::qubit::h(1).controlled_by(0,1));
    state = circuit.run(state);
    if (std::abs(state.amplitude(3) + state.amplitude(2)) > 1e-12) return 1;
    if (qudiv::schmidt(qudiv::bell()).rank() != 2) return 1;
    if (qudiv::protocols::decode_pair(qudiv::protocols::encode_pair(3,2,1)).size() != 9) return 1;
    qudiv::Engine rng(12);
    if (qudiv::measure(state,rng,{0}) != qudiv::Outcome{1}) return 1;
    return std::abs(std::norm(state.amplitude(3)) - 0.5) < 1e-12 ? 0 : 1;
}
