#pragma once
#include <qudiv/gates/Gate.hpp>
#include <concepts>
#include <cstdint>
#include <utility>

namespace qudiv {

class QuantumCircuit {
public:
    explicit QuantumCircuit(std::vector<std::size_t> dimensions);
    explicit QuantumCircuit(const QuantumRegister& reg);

    const QuantumRegister& getRegister() const noexcept { return reg_; }
    std::size_t size() const noexcept { return operations_.size(); }
    const Gate& operation(std::size_t index) const { return *operations_.at(index); }
    std::size_t depth() const;
    void validate() const;
    bool is_unitary() const noexcept;

    // Copy concrete lvalues, move temporaries and adopt polymorphic adjoints.
    template<std::derived_from<Gate> G>
    QuantumCircuit& add(G gate) {
        return insert(size(), std::make_unique<G>(std::move(gate)));
    }
    template<std::derived_from<Gate> G>
    QuantumCircuit& insert(std::size_t index, G gate) {
        return insert(index, std::make_unique<G>(std::move(gate)));
    }
    QuantumCircuit& add(std::unique_ptr<Gate> gate);
    QuantumCircuit& insert(std::size_t index, std::unique_ptr<Gate> gate);

    QuantumCircuit& x(std::size_t target, std::int64_t power = 1);
    QuantumCircuit& z(std::size_t target, std::int64_t power = 1);
    QuantumCircuit& f(std::size_t target);
    QuantumCircuit& csum(std::size_t control, std::size_t target);

    // Chronological composition. Neither operand is modified.
    [[nodiscard]] QuantumCircuit compose(const QuantumCircuit& next) const;
    [[nodiscard]] QuantumCircuit inverse() const;
    [[nodiscard]] StateVector run() const;
    [[nodiscard]] StateVector run(const StateVector& initial) const;

private:
    QuantumRegister reg_;
    std::vector<std::shared_ptr<const Gate>> operations_;
};

} // namespace qudiv
