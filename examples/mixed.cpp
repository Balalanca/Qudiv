#include <qudiv/core/QuantumRegister.hpp>
#include <array>
#include <iostream>

int main() {
    const qudiv::QuantumRegister reg({2, 3, 4});
    const std::array<std::size_t, 3> digits{1, 2, 3};
    const auto index = reg.flat_index(digits);
    std::cout << "Dimension " << reg.total_dimension() << ", |1,2,3> has index " << index << '\n';
    return index == 23 ? 0 : 1;
}
