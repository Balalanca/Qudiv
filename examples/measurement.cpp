#include <qudiv/Measurement.hpp>
#include <iostream>

int main() {
    using namespace qudiv;
    QuantumRegister reg({3,3});
    StateVector zero(reg);
    Engine rng(42);
    QuantumCircuit pair(reg);
    pair.f(0).csum(0,1);
    auto marginal = Distribution(pair.run(), {0});
    for (auto p : marginal.probabilities()) std::cout << p << ' ';
    std::cout << '\n';
    ShotCircuit program(reg);
    program.append(pair).measure({0})
        .if_equal(0, {1}, QuantumCircuit(reg).x(1,-1))
        .if_equal(0, {2}, QuantumCircuit(reg).x(1,-2))
        .measure({1});
    auto counts = program.run_shots(zero, rng, 100);
    std::cout << counts.at({0}) << " corrected shots\n";
    return counts.at({0}) == 100 ? 0 : 1;
}
