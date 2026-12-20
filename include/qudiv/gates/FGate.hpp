#pragma once
#include <qudiv/gates/Gate.hpp>

namespace qudiv {

class FGate final : public Gate {
public:
    explicit FGate(std::size_t target) : Gate({target}) {}

private:
    void apply_kernel(StateVector& state) const override;
};

} // namespace qudiv
