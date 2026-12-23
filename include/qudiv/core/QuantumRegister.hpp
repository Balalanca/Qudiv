#pragma once
#include <cstddef>
#include <span>
#include <vector>

namespace qudiv {

// Describes the tensor factors. Subsystem zero is the most significant digit.
class QuantumRegister {
public:
    explicit QuantumRegister(std::vector<std::size_t> dims);
    bool operator==(const QuantumRegister&) const = default;
    std::size_t size() const noexcept { return dimensions_.size(); }
    std::size_t dimension(std::size_t target) const { return dimensions_.at(target); }
    std::size_t stride(std::size_t target) const { return strides_.at(target); }
    std::size_t total_dimension() const noexcept { return total_; }

    std::size_t flat_index(std::span<const std::size_t> digits) const;
    std::size_t coordinate(std::size_t flat, std::size_t target) const;
    void coordinates(std::size_t flat, std::span<std::size_t> output) const;

private:
    std::vector<std::size_t> dimensions_;
    std::vector<std::size_t> strides_;
    std::size_t total_ = 1;
};

} // namespace qudiv
