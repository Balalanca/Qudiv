#include "test_utils.hpp"
#include <qudiv/circuit/StateVectorSimulator.hpp>
#include <qudiv/gates/FGate.hpp>
#include <qudiv/gates/IdentityGate.hpp>
#include <qudiv/gates/MultiQudit.hpp>
#include <qudiv/gates/Qubit.hpp>
#include <qudiv/gates/XGate.hpp>
#include <qudiv/gates/ZGate.hpp>
#include <limits>
#include <numbers>

namespace qudiv::testing {
namespace {
using Data = std::vector<StateVector::Amplitude>;

bool matches(const StateVector& state, const StateVector& reference) {
    if (state.getRegister() != reference.getRegister()) return false;
    for (std::size_t k = 0; k < state.size(); ++k)
        if (!(std::abs(state.amplitude(k)-reference.amplitude(k)) < 1e-12)) return false;
    return true;
}

// Classification probe only. No measurement kernel is introduced here.
struct Irreversible final : Gate {
    Irreversible() : Gate({0}) {}
    bool is_unitary() const noexcept override { return false; }
    void apply_kernel(StateVector&) const override {}
    std::unique_ptr<Gate> adjoint() const override {
        throw std::runtime_error("Inverse preflight did not run");
    }
};
} // namespace

void Suite::circuits() {
    const QuantumRegister reg({3,2,3});
    QuantumCircuit empty(reg);
    check(empty.size() == 0 && empty.depth() == 0, "empty schedule");
    check(matches(empty.inverse().run(), StateVector(reg)), "empty inverse");
    const StateVector seed(reg, [] {
        Data a(18);
        a[1] = 0.6;
        a[17] = {0,0.8};
        return a;
    }());
    check(matches(empty.run(seed),seed), "empty circuit preserves initial state");

    QuantumCircuit left(reg), right(reg);
    left.x(0,-1).add(qubit::ry(1,0.4)).f(2);
    right.csum(0,2).add(ControlledPhaseGate(1,2)).add(SwapGate(0,2));
    const auto combined = left.compose(right);
    combined.validate();
    check(left.depth() == 1 && right.depth() == 3, "independent and overlapping layers");
    check(combined.size() == 6 && combined.depth() == 4, "critical path after composition");
    check(combined.operation(3).targets()[0] == 0 && combined.operation(3).targets()[1] == 2,
          "inspect ordered operands");
    check(left.size() == 3 && right.size() == 3, "composition leaves inputs unchanged");
    check(left.compose(left).size() == 6, "self composition");
    check(combined.is_unitary(), "all built-ins invertible");
    StateVector direct(seed);
    XGate(0,-1).apply(direct);
    qubit::ry(1,0.4).apply(direct);
    FGate(2).apply(direct);
    CSUMGate(0,2).apply(direct);
    ControlledPhaseGate(1,2).apply(direct);
    SwapGate(0,2).apply(direct);
    const auto result = combined.run(seed);
    check(matches(result,direct), "direct execution equivalence");
    check(matches(result, right.run(left.run(seed))), "chronological composition");
    check(matches(result,StateVectorSimulator{}.run(combined,seed)), "standalone simulator");
    check(seed.amplitude(1) == 0.6 && seed.amplitude(17).imag() == 0.8, "caller state unchanged");
    check(matches(combined.inverse().run(result),seed),"inverse on supplied state");
    check(matches(combined.run(combined.inverse().run(seed)),seed),"opposite inverse order");
    check(matches(combined.inverse().inverse().run(seed),result),"double inverse");
    check(matches(combined.compose(combined.inverse()).run(seed),seed),"composed inverse");
    check(matches(combined.run(seed),result),"repeatable execution");

    // Independent tensor reference for every input |a,b,c>. Apply positive F
    // on a, then add a's output digit to c and apply Z on c.
    for (std::size_t d : {2u,3u,4u,5u}) {
        QuantumCircuit q({d,2,d});
        q.f(0).csum(0,2).z(2);
        const auto inverse = q.inverse();
        const auto dim = static_cast<double>(d);
        for (std::size_t a = 0; a < d; ++a)
            for (std::size_t b = 0; b < 2; ++b)
                for (std::size_t c = 0; c < d; ++c) {
                    const auto p = (a*2+b)*d+c;
                    Data input(2*d*d), expected(2*d*d);
                    input[p] = 1;
                    for (std::size_t k = 0; k < d; ++k) {
                        const auto j = (c+k)%d;
                        const double angle = 2*std::numbers::pi*static_cast<double>(a*k+j)/dim;
                        expected[(k*2+b)*d+j] = std::polar(1/std::sqrt(dim),angle);
                    }
                    const StateVector initial(q.getRegister(),input);
                    const auto actual = q.run(initial);
                    const auto tag = " d=" + std::to_string(d) + " p=" + std::to_string(p);
                    check(matches(actual,StateVector(q.getRegister(),expected)), "tensor reference" + tag);
                    check(matches(inverse.run(actual),initial),"basis recovery" + tag);
                    check(approximately_equal(actual.norm_squared(),1),"norm" + tag);
                }
    }

    QuantumCircuit other(reg);
    other.add(IdentityGate(0)).add(DiagonalGate(2,{0.0,0.3,-0.5}))
         .add(CSUMGate::mixed(0,1)).add(qubit::h(1).controlled_by(2,1))
         .add(FGate(0).adjoint());
    check(matches(other.inverse().run(other.run(seed)),seed),"diagonal, control, mixed and owned adjoint");
    QuantumCircuit joint({2,3,2});
    joint.add(MatrixGate({2,0},4,{1,0,0,0, 0,0,1,0, 0,1,0,0, 0,0,0,1}))
         .add(qubit::h(0).controlled_by(1,0)).x(1);
    check(joint.depth() == 3,"control wire constrains depth");
    check(matches(joint.inverse().run(joint.run()),StateVector(joint.getRegister())),"joint round trip");

    QuantumCircuit inserted({2});
    inserted.z(0);
    auto copy = inserted;
    XGate shift(0);
    copy.insert(0,shift);
    shift = XGate(0,0);
    check(complex_equal(copy.run().amplitude(1),-1),"insert before Z and snapshot gate");
    check(inserted.size() == 1 && inserted.run().amplitude(0) == 1.0,"copy has separate list");
    auto moved = std::move(copy);
    check(complex_equal(moved.run().amplitude(1),-1),"move construction");
    copy = combined;
    inserted = std::move(copy);
    check(matches(inserted.run(seed),result),"assignment replaces register and list");
    QuantumCircuit disjoint({2,2});
    disjoint.x(0).x(0);
    QuantumCircuit parallel({2,2});
    parallel.z(1);
    check(disjoint.compose(parallel).depth() == 2, "composition has no artificial barrier");

    QuantumCircuit bad(reg);
    check_throws<std::out_of_range>([&]{ bad.x(3); },"target out of range");
    check_throws<std::out_of_range>([&]{ bad.insert(1,FGate(0)); },"bad insert position");
    check_throws<std::out_of_range>([&]{ bad.operation(0); },"bad inspection index");
    check_throws<std::out_of_range>([&]{ bad.add(qubit::h(1).controlled_by(0,3)); },"bad condition");
    check_throws<std::invalid_argument>([&]{ bad.add(nullptr); },"missing gate");
    check_throws<std::invalid_argument>([&]{ bad.add(qubit::h(0)); },"wrong local matrix");
    check_throws<std::invalid_argument>([&]{ bad.add(DiagonalGate(1,{0,1,2})); },"phase count");
    check_throws<std::invalid_argument>([&]{ bad.csum(0,1); },"unequal CSUM");
    check_throws<std::invalid_argument>([&]{ bad.add(SwapGate(0,1)); },"unequal SWAP");
    check_throws<std::invalid_argument>([&]{ bad.csum(0,0); },"duplicate wires");
    check(bad.size() == 0, "failed insertions preserve list");
    const QuantumCircuit mismatch({3,3,2});
    check_throws<std::invalid_argument>([&]{ (void)bad.compose(mismatch); },"same length wrong shape");
    check_throws<std::invalid_argument>([&]{ (void)mismatch.run(seed); },"initial shape mismatch");
    bad.add(Irreversible{}).x(1);
    check(!bad.is_unitary(),"nonunitary classification");
    check_throws<std::logic_error>([&]{ (void)bad.inverse(); },"reject irreversible before adjoints");

    // Gate and circuit validation must work without allocating the numerical state.
    QuantumCircuit huge({std::numeric_limits<std::size_t>::max()});
    huge.x(0).validate();
    check(huge.depth() == 1,"metadata-only validation");
}
} // namespace qudiv::testing
