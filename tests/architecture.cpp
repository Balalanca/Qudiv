#include "test_utils.hpp"
#include <qudiv/gates/XGate.hpp>
#include <array>
#include <limits>
#include <type_traits>
#include <utility>

namespace qudiv::testing {
namespace {
using Digit = std::size_t;
using Digits = std::vector<Digit>;
using A = StateVector::Amplitude;
static_assert(std::is_same_v<decltype(std::declval<StateVector&>().amplitude(0)), const A&>);
static_assert(std::is_same_v<decltype(std::declval<StateVector&>().amplitudes()), std::span<const A>>);

// Tests dispatch only. No multi-qudit transformation is implemented.
struct Probe final : Gate {
    explicit Probe(Digits targets) : Gate(std::move(targets)) {}
    std::unique_ptr<Gate> adjoint() const override { return std::make_unique<Probe>(*this); }
    mutable bool called = false;
    void apply_kernel(StateVector&) const override { called = true; }
};
} // namespace

void Suite::architecture() {
    for (const auto& dims : {Digits{2}, Digits{5}, Digits{2,2,2}, Digits{3,3},
                             Digits{2,3,4}, Digits{3,2,5,2}}) {
        const QuantumRegister reg(dims);
        Digits expected(reg.size()), actual(reg.size());
        for (Digit n = 0; n < reg.total_dimension(); ++n) {
            const auto label = " at index " + std::to_string(n) + " of " +
                               std::to_string(reg.total_dimension());
            reg.coordinates(n, actual);
            check(actual == expected, "decode" + label);
            check(reg.flat_index(expected) == n, "encode" + label);
            for (Digit i = 0; i < reg.size(); ++i)
                check(reg.coordinate(n, i) == expected[i], "extract " + std::to_string(i) + label);
            // Independent odometer, no multiplication or division.
            for (Digit i = reg.size(); i > 0; --i) {
                if (++expected[i-1] < dims[i-1]) break;
                expected[i-1] = 0;
            }
        }
        check(expected == Digits(reg.size()), "last digit wraps");
    }

    const QuantumRegister r({2,3,4});
    check(r.stride(0) == 12 && r.stride(1) == 4 && r.stride(2) == 1, "suffix strides");
    check(r.flat_index(Digits{1,2,3}) == 23, "last basis state");
    Digits out(3);
    check_throws<std::out_of_range>([&]{ r.stride(3); }, "bad stride");
    check_throws<std::out_of_range>([&]{ r.coordinate(0,3); }, "bad target");
    check_throws<std::out_of_range>([&]{ r.coordinate(24,1); }, "bad flat");
    check_throws<std::out_of_range>([&]{ r.coordinates(24,out); }, "bad decode");
    check_throws<std::invalid_argument>([&]{ r.coordinates(0,{}); }, "bad buffer");
    check_throws<std::invalid_argument>([&]{ r.flat_index(Digits{1,2}); }, "missing digit");
    for (Digit i = 0; i < r.size(); ++i) {
        Digits bad(3);
        bad[i] = r.dimension(i);
        check_throws<std::out_of_range>([&]{ r.flat_index(bad); }, "digit equals radix");
    }
    constexpr auto max = std::numeric_limits<Digit>::max();
    const QuantumRegister huge({max});
    check(huge.flat_index(Digits{max-1}) == max-1, "metadata near size_t limit");
    check_throws<std::length_error>([&]{ StateVector s(huge); }, "storage too large");
    check_throws<std::overflow_error>([]{ QuantumRegister bad({2,max}); }, "suffix overflow");

    StateVector s(r);
    Probe pair({2,0});
    pair.apply(s);
    check(pair.called && pair.targets()[0] == 2 && pair.targets()[1] == 0, "ordered nonadjacent targets");
    Probe bad({0,3});
    check_throws<std::out_of_range>([&]{ bad.apply(s); }, "bad second target");
    check(!bad.called, "check all targets before dispatch");
    check_throws<std::invalid_argument>([]{ Probe p({1,1}); }, "duplicate targets");
    check_throws<std::invalid_argument>([]{ Probe p({}); }, "empty targets");
    StateVector other(QuantumRegister({24}));
    check_throws<std::out_of_range>([&]{ XGate(1).apply(other); }, "equal length, different shape");
    XGate(1).apply(s);
    check(s.amplitudes()[4] == 1.0, "kernel updates view");
    s.assign_amplitudes(s.amplitudes());
    check(s.amplitude(4) == 1.0, "self replacement");
    s.assign_amplitudes();
    check(s.amplitude(0) == 1.0 && s.norm_squared() == 1.0, "reset");

    StateVector q(QuantumRegister({2}));
    for (double value : {std::numeric_limits<double>::quiet_NaN(),
                         std::numeric_limits<double>::infinity(), 2.0}) {
        check_throws<std::invalid_argument>([&]{ q.assign_amplitudes(std::array{A{1}, A{0,value}}); },
                                            "reject invalid imaginary part or norm");
        check(q.amplitude(0) == 1.0 && q.amplitude(1) == 0.0, "atomic replacement");
    }
    check_throws<std::invalid_argument>([&]{ q.assign_amplitudes(s.amplitudes()); }, "wrong shape");
    const auto tol = StateVector::normalization_tolerance;
    q.assign_amplitudes(std::array{A{1}, A{std::sqrt(tol/2)}});
    check(q.norm_squared() > 1.0, "accepted within tolerance without rescaling");
    check_throws<std::invalid_argument>([&]{ q.assign_amplitudes(std::array{A{1}, A{std::sqrt(2*tol)}}); },
                                        "outside tolerance");
}
} // namespace qudiv::testing
