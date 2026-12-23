#include <qudiv/gates/Gate.hpp>
#include <stdexcept>
#include <utility>

namespace qudiv {

Gate::Gate(std::vector<std::size_t> targets) : targets_(std::move(targets)) {
    if (targets_.empty()) throw std::invalid_argument("Missing gate targets");
    for (std::size_t i = 0; i < targets_.size(); ++i)
        for (std::size_t j = 0; j < i; ++j)
            if (targets_[i] == targets_[j]) throw std::invalid_argument("Repeated target");
}

void Gate::validate(const QuantumRegister& reg) const {
    for (auto i : targets_)
        if (i >= reg.size()) throw std::out_of_range("Invalid gate target");
    validate_dimensions(reg);
}

void Gate::apply(StateVector& state) const {
    if (state.size() != state.getRegister().total_dimension())
        throw std::logic_error("Inconsistent state storage");
    validate(state.getRegister());
    apply_kernel(state);
}

} // namespace qudiv
