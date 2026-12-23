#include <qudiv/circuit/StateVectorSimulator.hpp>
#include <stdexcept>

namespace qudiv {
namespace {
StateVector execute(const QuantumCircuit& circuit, StateVector state) {
    for (std::size_t index = 0; index < circuit.size(); ++index)
        circuit.operation(index).apply(state);
    return state;
}
} // namespace

StateVector StateVectorSimulator::run(const QuantumCircuit& circuit) const {
    circuit.validate();
    return execute(circuit, StateVector(circuit.getRegister()));
}

StateVector StateVectorSimulator::run(const QuantumCircuit& circuit, const StateVector& initial) const {
    if (initial.getRegister() != circuit.getRegister() ||
        initial.size() != circuit.getRegister().total_dimension())
        throw std::invalid_argument("Initial state register shape mismatch");
    circuit.validate();
    return execute(circuit, initial);
}

} // namespace qudiv
