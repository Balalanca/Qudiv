#pragma once
#include <qudiv/circuit/QuantumCircuit.hpp>
#include <map>
#include <optional>
#include <random>
#include <variant>

namespace qudiv {

using Outcome = std::vector<std::size_t>;
using Histogram = std::map<Outcome, std::size_t>;
using Engine = std::mt19937_64;

// Empty target lists select the entire register in tensor order.
class Distribution {
public:
    explicit Distribution(const StateVector& state, Outcome targets = {});
    const std::vector<double>& probabilities() const noexcept { return mass_; }
    Outcome sample(Engine& rng) const;
    Histogram sample(Engine& rng, std::size_t shots) const;

private:
    QuantumRegister labels_;
    std::vector<double> mass_, cumulative_;
};

// Project onto a specified outcome and return its Born probability.
double collapse(StateVector& state, const Outcome& targets, const Outcome& digits);
Outcome measure(StateVector& state, Engine& rng, const Outcome& targets = {});

struct Shot {
    StateVector state;
    std::vector<Outcome> records;
};

class ShotCircuit {
public:
    explicit ShotCircuit(const QuantumRegister& reg) : reg_(reg) {}
    ShotCircuit& append(QuantumCircuit block);
    ShotCircuit& measure(Outcome targets = {});
    ShotCircuit& if_equal(std::size_t record, Outcome digits, QuantumCircuit block);
    Shot run(const StateVector& initial, Engine& rng) const;
    // Counts the final measurement record after independent executions.
    Histogram run_shots(const StateVector& initial, Engine& rng, std::size_t shots) const;

private:
    struct Block {
        QuantumCircuit circuit;
        std::optional<std::size_t> record;
        Outcome digits;
    };
    void validate_block(const QuantumCircuit& block) const;
    QuantumRegister reg_;
    std::vector<std::variant<Block, Outcome>> steps_;
};

} // namespace qudiv
