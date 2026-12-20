#pragma once
#include <qudiv/gates/Gate.hpp>

namespace qudiv {

class ZGate final : public Gate {
public:
    explicit ZGate(std::size_t target) : Gate({target}) {}

private:
    void apply_kernel(StateVector& state) const override;
};

} // namespace qudiv
