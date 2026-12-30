#include <qudiv/Analysis.hpp>
#include <qudiv/Measurement.hpp>
#include <qudiv/gates/DiagonalGate.hpp>
#include <qudiv/gates/FGate.hpp>
#include <qudiv/gates/MultiQudit.hpp>
#include <qudiv/gates/XGate.hpp>
#include <qudiv/gates/ZGate.hpp>
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <iostream>
#include <string>

namespace {
using namespace qudiv;
using Clock = std::chrono::steady_clock;
double checksum = 0;

void profile(const std::string& name, const Wires& shape) {
    QuantumRegister reg(shape);
    const auto n = reg.total_dimension();
    const auto last = reg.size()-1;
    std::vector<StateVector::Amplitude> data(n);
    const double scale = 1/std::sqrt(static_cast<double>(n));
    for (std::size_t i = 0; i < n; ++i)
        data[i] = std::polar(scale,0.07*static_cast<double>(i));
    const StateVector initial(reg,data);
    StateVector state(initial);
    auto time = [&](const std::string& op, std::size_t batch, auto work) {
        std::array<double,7> samples{};
        checksum += work();
        for (auto& sample : samples) {
            state = initial;
            const auto start = Clock::now();
            for (std::size_t i = 0; i < batch; ++i) checksum += work();
            sample = std::chrono::duration<double,std::micro>(Clock::now()-start).count()
                     / static_cast<double>(batch);
        }
        std::sort(samples.begin(),samples.end());
        std::cout << name << ',' << n << ',' << n*sizeof(StateVector::Amplitude)
                  << ',' << op << ',' << batch << ',' << samples.front()
                  << ',' << samples[3] << ',' << samples.back() << '\n';
    };
    const auto batch = std::max<std::size_t>(4,524288/n);
    time("initialize",batch,[&]{ return StateVector(reg).amplitude(0).real(); });
    auto gate = [&](const std::string& op, const Gate& g) {
        time(op,batch,[&]{ g.apply(state); return state.amplitude(1).real(); });
    };
    for (auto target : {std::size_t{0},last}) {
        const std::string suffix = target == 0 ? "_first" : "_last";
        gate("X"+suffix,XGate(target));
        gate("Z"+suffix,ZGate(target));
        gate("F"+suffix,FGate(target));
        gate("diagonal"+suffix,DiagonalGate(target,std::vector<double>(shape[target],0.3)));
    }
    gate("CSUM",CSUMGate::mixed(0,last));
    gate("controlled_phase",ControlledPhaseGate(0,last));
    for (auto rounds : {1,8}) {
        QuantumCircuit circuit(reg);
        for (int i = 0; i < rounds; ++i)
            circuit.f(0).z(last).x(0).add(CSUMGate::mixed(0,last));
        time("circuit_"+std::to_string(4*rounds),std::max<std::size_t>(1,batch/8),
             [&]{ return circuit.run(initial).amplitude(0).real(); });
    }
    time("marginal",batch,[&]{ return Distribution(initial,{last}).probabilities()[0]; });
    const Distribution dist(initial);
    Engine rng(42);
    time("sample",4096,[&]{ return static_cast<double>(dist.sample(rng)[0]); });
    time("reduce",batch,[&]{ return reduced_density(initial,{0})(0,0).real(); });
}
} // namespace

int main() {
    std::cout << "shape,D,state_bytes,operation,batch,min_us,median_us,max_us\n";
    profile("2^8",Wires(8,2));
    profile("2^15",Wires(15,2));
    profile("3^8",Wires(8,3));
    profile("5x2^10x3",{5,2,2,2,2,2,2,2,2,2,2,3});
    std::cerr << "checksum " << checksum << '\n';
    return std::isfinite(checksum) ? 0 : 1;
}
