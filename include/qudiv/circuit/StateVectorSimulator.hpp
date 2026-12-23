#pragma once
#include <qudiv/circuit/QuantumCircuit.hpp>

namespace qudiv {

class StateVectorSimulator {
public:
    [[nodiscard]] StateVector run(const QuantumCircuit& circuit) const;
    [[nodiscard]] StateVector run(const QuantumCircuit& circuit, const StateVector& initial) const;
};

} // namespace qudiv
