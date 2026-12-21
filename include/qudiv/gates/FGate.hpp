#pragma once
#include <qudiv/gates/Gate.hpp>

namespace qudiv {

class FGate final : public Gate {
public:
    explicit FGate(std::size_t target) : Gate({target}) {}
    std::unique_ptr<Gate> adjoint() const override;

private:
    bool inverse_ = false;
    void apply_kernel(StateVector& state) const override;
};

} // namespace qudiv
