#pragma once
#include <qudiv/gates/Gate.hpp>

namespace qudiv {

class XGate final : public Gate {
public:
    explicit XGate(std::size_t target) : Gate({target}) {}

private:
    void apply_kernel(StateVector& state) const override;
};

} // namespace qudiv
