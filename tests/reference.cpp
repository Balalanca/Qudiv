#include "test_utils.hpp"
#include <qudiv/gates/FGate.hpp>
#include <qudiv/gates/XGate.hpp>
#include <qudiv/gates/ZGate.hpp>
#include <array>
#include <numbers>

namespace qudiv::testing {

void Suite::reference() {
    using A = StateVector::Amplitude;
    const QuantumRegister reg({2,3,4});
    // Enumerate the tensor basis independently of QuantumRegister indexing.
    std::vector<std::array<unsigned,3>> basis;
    std::vector<A> input;
    double sum = 0;
    for (unsigned a = 0; a < 2; ++a)
        for (unsigned b = 0; b < 3; ++b)
            for (unsigned c = 0; c < 4; ++c) {
                basis.push_back({a,b,c});
                input.emplace_back(1.0 + a + 3*b + c*c, 2.0*b - a - c);
                sum += std::norm(input.back());
            }
    for (auto& z : input) z /= std::sqrt(sum);

    for (unsigned t = 0; t < 3; ++t) {
        const unsigned d = t + 2;
        const double angle = 2 * std::numbers::pi / d;
        const A omega(std::cos(angle), std::sin(angle));
        std::vector<A> roots(d, 1.0);
        for (unsigned j = 1; j < d; ++j) roots[j] = roots[j-1] * omega;
        const XGate x(t);
        const ZGate z(t);
        const FGate f(t);
        for (const Gate* gate : std::array<const Gate*,3>{&x,&z,&f}) {
            StateVector state(reg, input);
            gate->apply(state);
            const auto label = std::string(gate == &x ? "X" : gate == &z ? "Z" : "F")
                               + " target " + std::to_string(t);
            check(approximately_equal(state.norm_squared(), 1), label + " norm");
            // Evaluate rows of I tensor ... tensor U tensor ... tensor I.
            for (std::size_t row = 0; row < basis.size(); ++row) {
                A expected{};
                const auto k = basis[row][t];
                for (std::size_t col = 0; col < basis.size(); ++col) {
                    auto digits = basis[col];
                    const auto j = digits[t];
                    digits[t] = k;
                    if (digits != basis[row]) continue;
                    A entry{};
                    if (gate == &x) entry = k == (j+1)%d ? 1.0 : 0.0;
                    if (gate == &z && j == k) entry = roots[j];
                    if (gate == &f) entry = roots[(j*k)%d] / std::sqrt(double(d));
                    expected += entry * input[col];
                }
                check(complex_equal(state.amplitude(row), expected), label + " row " + std::to_string(row));
            }
        }
        StateVector zx(reg, input), xz(reg, input);
        x.apply(zx);
        z.apply(zx);
        z.apply(xz);
        x.apply(xz);
        for (std::size_t i = 0; i < input.size(); ++i)
            check(complex_equal(zx.amplitude(i), omega*xz.amplitude(i)), "ZX = omega XZ");
    }
}
} // namespace qudiv::testing
