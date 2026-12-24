#include "test_utils.hpp"
#include <qudiv/Measurement.hpp>
#include <numeric>

namespace qudiv::testing {
void Suite::measurement() {
    Engine rng(42);
    QuantumRegister reg({2,3,2});
    for (std::size_t i = 0; i < 12; ++i) {
        std::vector<StateVector::Amplitude> data(12);
        data[i] = {0,1};
        StateVector state(reg, data);
        check(measure(state, rng) == Outcome{i/6,i/2%3,i%2}, "basis digits");
        check(state.amplitude(i) == data[i], "basis phase");
        check(measure(state, rng, {2,1}) == Outcome{i%2,i/2%3}, "ordered digits");
    }
    std::vector<StateVector::Amplitude> data(12);
    data[1] = {0,0.3};
    data[7] = -0.4;
    data[4] = std::sqrt(0.75);
    StateVector state(reg, data);
    const auto full = Distribution(state).probabilities();
    check(approximately_equal(std::accumulate(full.begin(), full.end(), 0.0),1), "Born sum");
    check(approximately_equal(full[1],0.09) && approximately_equal(full[7],0.16), "Born weights");
    const auto p = Distribution(state,{2,1}).probabilities();
    check(p.size() == 6 && approximately_equal(p[3],0.25) && approximately_equal(p[2],0.75),
          "trace out first qubit");
    check_throws<std::domain_error>([&]{ collapse(state,{1},{1}); }, "zero mass");
    check_throws<std::invalid_argument>([&]{ collapse(state,{1},{}); }, "digit count");
    check_throws<std::out_of_range>([&]{ collapse(state,{1},{3}); }, "digit range");
    check_throws<std::invalid_argument>([&]{ measure(state,rng,{0,0}); }, "duplicate");
    check_throws<std::out_of_range>([&]{ measure(state,rng,{3}); }, "bad wire");
    for (std::size_t i = 0; i < 12; ++i) check(state.amplitude(i)==data[i], "atomic rejection");
    check(approximately_equal(collapse(state,{2,1},{1,0}),0.25), "conditional mass");
    check(complex_equal(state.amplitude(1),{0,0.6}) && complex_equal(state.amplitude(7),-0.8),
          "relative phase preserved");
    check(approximately_equal(state.norm_squared(),1), "conditional norm");

    for (std::size_t d : {2u,3u,5u}) {
        QuantumRegister pair({d,d});
        QuantumCircuit prep(pair);
        prep.f(0).csum(0,1);
        StateVector zero(pair);
        const auto entangled = prep.run();
        Distribution marginal(entangled,{1});
        Engine a(77), b(77);
        auto counts = marginal.sample(a, 20000);
        check(counts == marginal.sample(b,20000), "fixed seed replay");
        check(marginal.sample(a,0).empty(), "no draws");
        const double q = 1.0/static_cast<double>(d);
        for (std::size_t j = 0; j < d; ++j) {
            check(approximately_equal(marginal.probabilities()[j],q), "uniform marginal");
            check(std::abs(static_cast<double>(counts.at({j})) - 20000*q)
                  < 7*std::sqrt(20000*q*(1-q)), "seven sigma bound");
        }
        ShotCircuit program(pair);
        program.append(prep).measure({1}).measure({0}).measure({1});
        for (std::size_t j = 1; j < d; ++j)
            program.if_equal(0,{j},QuantumCircuit(pair).x(0,-static_cast<std::int64_t>(j)));
        program.measure();
        Engine first(123), replay(123);
        for (int i = 0; i < 64; ++i) {
            const auto shot = program.run(zero,first);
            const auto& r = shot.records;
            check(r[0]==r[1] && r[1]==r[2], "correlation and repeatability");
            check(r[3]==Outcome{0,r[0][0]}, "classical correction");
            check(approximately_equal(shot.state.norm_squared(),1), "shot norm");
        }
        Engine fresh(123);
        const auto results = program.run_shots(zero,fresh,500);
        check(results == program.run_shots(zero,replay,500), "execution replay");
        check(results.size()==d && zero.amplitude(0)==StateVector::Amplitude(1), "fresh inputs");
        check_throws<std::logic_error>([&]{ ShotCircuit(pair).run_shots(zero,a,1); }, "no record");
        check_throws<std::out_of_range>([&]{ program.if_equal(4,{0},prep); }, "future read");
        check_throws<std::out_of_range>([&]{ program.if_equal(0,{d},prep); }, "invalid value");
        check_throws<std::invalid_argument>([&]{ program.append(QuantumCircuit(reg)); }, "block shape");
        check_throws<std::invalid_argument>([&]{ program.run(state,a); }, "input shape");
    }
}
} // namespace qudiv
