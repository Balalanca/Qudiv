#include <qudiv/Analysis.hpp>
#include <cmath>
#include <iostream>

int main() {
    const auto pair = qudiv::bell(3,1,2);
    const auto local = qudiv::partial_trace(pair,{1});
    const auto bits = qudiv::von_neumann_entropy(local);
    std::cout << "Schmidt rank " << qudiv::schmidt(pair).rank()
              << ", local entropy " << bits << " bits\n";
    return std::abs(bits - std::log2(3.0)) < 1e-12 ? 0 : 1;
}
