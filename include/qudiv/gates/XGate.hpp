#pragma once
#include <qudiv/gates/Gate.hpp>
#include <cstdint>

namespace qudiv {

class XGate final : public Gate {
public:
    explicit XGate(std::size_t target, std::int64_t power = 1) : Gate({target}), power_(power) {}
    std::unique_ptr<Gate> adjoint() const override;

private:
    std::int64_t power_;
    bool inverse_ = false;
    void apply_kernel(StateVector& state) const override;
};

} // namespace qudiv
