#include <qudiv/core/QuantumRegister.hpp>
#include <limits>
#include <stdexcept>
#include <utility>

namespace qudiv {

QuantumRegister::QuantumRegister(std::vector<std::size_t> dims)
    : dimensions_(std::move(dims)), strides_(dimensions_.size()) {
    if (size() == 0) throw std::invalid_argument("Empty quantum register");
    for (auto i = size(); i != 0; --i) {
        const auto d = dimensions_[i - 1];
        if (d < 2) throw std::invalid_argument("Dimension below two");
        if (total_ > std::numeric_limits<std::size_t>::max() / d)
            throw std::overflow_error("Hilbert dimension exceeds size_t");
        strides_[i - 1] = total_;
        total_ *= d;
    }
}

std::size_t QuantumRegister::flat_index(std::span<const std::size_t> digits) const {
    if (digits.size() != size()) throw std::invalid_argument("Wrong coordinate count");
    std::size_t flat = 0;
    for (std::size_t i = 0; i < size(); ++i) {
        if (digits[i] >= dimensions_[i]) throw std::out_of_range("Invalid basis digit");
        flat += digits[i] * strides_[i];
    }
    return flat;
}

std::size_t QuantumRegister::coordinate(std::size_t flat, std::size_t target) const {
    if (flat >= total_) throw std::out_of_range("Invalid basis index");
    return (flat / stride(target)) % dimension(target);
}

void QuantumRegister::coordinates(std::size_t flat, std::span<std::size_t> output) const {
    if (output.size() != size()) throw std::invalid_argument("Wrong output length");
    if (flat >= total_) throw std::out_of_range("Invalid basis index");
    for (std::size_t i = 0; i < size(); ++i)
        output[i] = (flat / strides_[i]) % dimensions_[i];
}

} // namespace qudiv
