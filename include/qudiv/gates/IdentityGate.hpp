#pragma once
#include <qudiv/gates/Gate.hpp>

namespace qudiv {

class IdentityGate final : public Gate {
public:
    explicit IdentityGate(std::size_t target) : Gate({target}) {}
    std::unique_ptr<Gate> adjoint() const override {
        return std::make_unique<IdentityGate>(*this);
    }

private:
    void apply_kernel(StateVector&) const override {}
};

} // namespace qudiv
