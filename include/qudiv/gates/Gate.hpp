#pragma once
#include <memory>
#include <qudiv/core/StateVector.hpp>

namespace qudiv {

class Gate {
public:
    virtual ~Gate() = default;
    std::span<const std::size_t> targets() const noexcept { return targets_; }
    [[nodiscard]] virtual std::unique_ptr<Gate> adjoint() const = 0;
    void apply(StateVector& state) const;

protected:
    explicit Gate(std::vector<std::size_t> targets);
    Gate(const Gate&) = default;
    Gate& operator=(const Gate&) = default;

private:
    std::vector<std::size_t> targets_;
    virtual void apply_kernel(StateVector& state) const = 0;
};

} // namespace qudiv
