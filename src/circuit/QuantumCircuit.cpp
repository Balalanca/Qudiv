#include <qudiv/circuit/StateVectorSimulator.hpp>
#include <qudiv/gates/FGate.hpp>
#include <qudiv/gates/MultiQudit.hpp>
#include <qudiv/gates/XGate.hpp>
#include <qudiv/gates/ZGate.hpp>
#include <algorithm>
#include <stdexcept>

namespace qudiv {

QuantumCircuit::QuantumCircuit(std::vector<std::size_t> dimensions)
    : reg_(std::move(dimensions)) {}

QuantumCircuit::QuantumCircuit(const QuantumRegister& reg) : reg_(reg) {
    if (reg_.size() == 0) throw std::invalid_argument("Circuit needs a register");
}

QuantumCircuit& QuantumCircuit::add(std::unique_ptr<Gate> gate) {
    return insert(size(), std::move(gate));
}

QuantumCircuit& QuantumCircuit::insert(std::size_t index, std::unique_ptr<Gate> gate) {
    if (index > size()) throw std::out_of_range("Circuit insertion index");
    if (!gate) throw std::invalid_argument("Missing operation");
    gate->validate(reg_);
    auto position = operations_.cbegin() + static_cast<std::ptrdiff_t>(index);
    operations_.insert(position, std::shared_ptr<const Gate>(std::move(gate)));
    return *this;
}

QuantumCircuit& QuantumCircuit::x(std::size_t t, std::int64_t power) {
    return add(XGate(t,power));
}

QuantumCircuit& QuantumCircuit::z(std::size_t t, std::int64_t power) {
    return add(ZGate(t,power));
}

QuantumCircuit& QuantumCircuit::f(std::size_t t) {
    return add(FGate(t));
}

QuantumCircuit& QuantumCircuit::csum(std::size_t c, std::size_t t) {
    return add(CSUMGate(c,t));
}

void QuantumCircuit::validate() const {
    if (reg_.size() == 0) throw std::logic_error("Circuit has no register");
    for (const auto& gate : operations_) gate->validate(reg_);
}

bool QuantumCircuit::is_unitary() const noexcept {
    for (const auto& gate : operations_)
        if (!gate->is_unitary()) return false;
    return true;
}

std::size_t QuantumCircuit::depth() const {
    // Operations sharing a subsystem must remain in chronological order.
    std::vector<std::size_t> last(reg_.size());
    std::size_t result = 0;
    for (const auto& gate : operations_) {
        std::size_t layer = 1;
        for (auto wire : gate->targets()) layer = std::max(layer, last.at(wire) + 1);
        for (auto wire : gate->targets()) last[wire] = layer;
        result = std::max(result, layer);
    }
    return result;
}

QuantumCircuit QuantumCircuit::compose(const QuantumCircuit& next) const {
    if (reg_ != next.reg_) throw std::invalid_argument("Circuit register shape mismatch");
    QuantumCircuit result(*this);
    result.operations_.insert(result.operations_.end(), next.operations_.begin(), next.operations_.end());
    return result;
}

QuantumCircuit QuantumCircuit::inverse() const {
    if (!is_unitary()) throw std::logic_error("Cannot invert a nonunitary circuit");
    QuantumCircuit result(reg_);
    result.operations_.reserve(size());
    for (auto it = operations_.rbegin(); it != operations_.rend(); ++it)
        result.add((*it)->adjoint());
    return result;
}

StateVector QuantumCircuit::run() const {
    return StateVectorSimulator{}.run(*this);
}

StateVector QuantumCircuit::run(const StateVector& initial) const {
    return StateVectorSimulator{}.run(*this, initial);
}

} // namespace qudiv
