#include <qudiv/Measurement.hpp>
#include <algorithm>
#include <cmath>
#include <numeric>
#include <stdexcept>

namespace qudiv {
namespace {
QuantumRegister layout(const QuantumRegister& reg, const Outcome& targets) {
    if (reg.size() == 0) throw std::invalid_argument("Empty register");
    if (targets.empty()) return reg;
    Outcome dims;
    std::vector<bool> used(reg.size());
    for (auto t : targets) {
        if (used.at(t)) throw std::invalid_argument("Duplicate measurement target");
        used[t] = true;
        dims.push_back(reg.dimension(t));
    }
    return QuantumRegister(std::move(dims));
}

void validate_state(const StateVector& state) {
    const double norm = state.norm_squared();
    if (!std::isfinite(norm) || std::abs(norm - 1) > StateVector::normalization_tolerance)
        throw std::invalid_argument("Measurement needs a normalized state");
}

std::size_t bin(const QuantumRegister& reg, const Outcome& targets, std::size_t flat) {
    if (targets.empty()) return flat;
    std::size_t index = 0;
    for (auto t : targets)
        index = index * reg.dimension(t) + reg.coordinate(flat, t);
    return index;
}
} // namespace

Distribution::Distribution(const StateVector& state, Outcome targets)
    : labels_(layout(state.getRegister(), targets)) {
    validate_state(state);
    mass_.resize(labels_.total_dimension());
    cumulative_.resize(mass_.size());
    // Reuse the CDF buffer for compensated per-bin sums.
    for (std::size_t i = 0; i < state.size(); ++i) {
        const auto k = bin(state.getRegister(), targets, i);
        const double term = std::norm(state.amplitude(i)) - cumulative_[k];
        const double sum = mass_[k] + term;
        cumulative_[k] = (sum - mass_[k]) - term;
        mass_[k] = sum;
    }
    std::partial_sum(mass_.begin(), mass_.end(), cumulative_.begin());
}

Outcome Distribution::sample(Engine& rng) const {
    const double u = static_cast<double>(rng() >> 11) * 0x1p-53;
    const double total = cumulative_.back();
    const double point = std::min(u * total, std::nextafter(total, 0.0));
    const auto it = std::upper_bound(cumulative_.begin(), cumulative_.end(), point);
    Outcome digits(labels_.size());
    labels_.coordinates(static_cast<std::size_t>(it - cumulative_.begin()), digits);
    return digits;
}

Histogram Distribution::sample(Engine& rng, std::size_t shots) const {
    Histogram counts;
    for (std::size_t i = 0; i < shots; ++i) ++counts[sample(rng)];
    return counts;
}

namespace {
double project(StateVector& state, const Outcome& targets, const Outcome& digits,
               const Distribution& distribution) {
    const auto& reg = state.getRegister();
    const auto selected = layout(reg, targets).flat_index(digits);

    const double p = distribution.probabilities().at(selected);
    if (!(p > 0)) throw std::domain_error("Impossible outcome");
    std::vector<StateVector::Amplitude> values(state.size());
    for (std::size_t i = 0; i < state.size(); ++i)
        if (bin(reg, targets, i) == selected) values[i] = state.amplitude(i);
    const double scale = std::sqrt(p);
    for (auto& value : values) value /= scale;
    state.assign_amplitudes(values);
    return p;
}

} // namespace

double collapse(StateVector& state, const Outcome& targets, const Outcome& digits) {
    return project(state, targets, digits, Distribution(state, targets));
}

Outcome measure(StateVector& state, Engine& rng, const Outcome& targets) {
    const Distribution distribution(state, targets);
    auto digits = distribution.sample(rng);
    project(state, targets, digits, distribution);
    return digits;
}

void ShotCircuit::validate_block(const QuantumCircuit& block) const {
    if (block.getRegister() != reg_ || !block.is_unitary())
        throw std::invalid_argument("Expected compatible unitary circuit");
    block.validate();
}

ShotCircuit& ShotCircuit::append(QuantumCircuit block) {
    validate_block(block);
    steps_.emplace_back(Block{std::move(block), std::nullopt, {}});
    return *this;
}

ShotCircuit& ShotCircuit::measure(Outcome targets) {
    layout(reg_, targets);
    steps_.emplace_back(std::move(targets));
    return *this;
}

ShotCircuit& ShotCircuit::if_equal(std::size_t record, Outcome digits, QuantumCircuit block) {
    validate_block(block);
    std::size_t index = 0;
    for (const auto& step : steps_) {
        if (const auto* targets = std::get_if<Outcome>(&step); targets && index++ == record) {
            layout(reg_, *targets).flat_index(digits);
            steps_.emplace_back(Block{std::move(block), record, std::move(digits)});
            return *this;
        }
    }
    throw std::out_of_range("Unknown measurement record");
}

Shot ShotCircuit::run(const StateVector& initial, Engine& rng) const {
    if (initial.getRegister() != reg_) throw std::invalid_argument("Initial register mismatch");
    validate_state(initial);
    Shot shot{initial, {}};
    for (const auto& step : steps_) {
        if (const auto* block = std::get_if<Block>(&step)) {
            if (!block->record || shot.records.at(*block->record) == block->digits)
                shot.state = block->circuit.run(shot.state);
        } else {
            shot.records.push_back(qudiv::measure(shot.state, rng, std::get<Outcome>(step)));
        }
    }
    return shot;
}

Histogram ShotCircuit::run_shots(const StateVector& initial, Engine& rng, std::size_t shots) const {
    if (std::none_of(steps_.begin(), steps_.end(), [](const auto& step) {
            return std::holds_alternative<Outcome>(step);
        })) throw std::logic_error("No measurement to count");
    if (initial.getRegister() != reg_) throw std::invalid_argument("Initial register mismatch");
    Histogram counts;
    for (std::size_t i = 0; i < shots; ++i) ++counts[run(initial, rng).records.back()];
    return counts;
}
} // namespace qudiv
