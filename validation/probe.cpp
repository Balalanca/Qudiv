#include <qudiv/Analysis.hpp>
#include <qudiv/Protocols.hpp>
#include <qudiv/Measurement.hpp>
#include <qudiv/gates/FGate.hpp>
#include <qudiv/gates/IdentityGate.hpp>
#include <qudiv/gates/MultiQudit.hpp>
#include <qudiv/gates/Qubit.hpp>
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <stdexcept>

namespace {
using namespace qudiv;
using C = StateVector::Amplitude;

void emit(std::span<const C> values) {
    for (auto z : values) std::cout << z.real() << ' ' << z.imag() << ' ';
    std::cout << '\n';
}

StateVector random_state(const QuantumRegister& reg, Engine& rng) {
    std::vector<C> data(reg.total_dimension());
    auto draw = [&] { return static_cast<double>(rng() >> 11)*0x1p-52 - 1; };
    double norm = 0;
    for (auto& z : data) {
        z = {draw(),draw()};
        norm += std::norm(z);
    }
    for (auto& z : data) z /= std::sqrt(norm);
    return StateVector(reg,data);
}

void trial(const Wires& shape, std::size_t t, Engine& rng) {
    const QuantumRegister reg(shape);
    const auto input = random_state(reg,rng);
    std::cout << shape[0] << ' ' << shape[1] << ' ' << shape[2] << ' ' << t << '\n';
    emit(input.amplitudes());
    QuantumCircuit circuit(reg);
    std::vector<double> angles(reg.dimension(t));
    for (std::size_t j = 0; j < angles.size(); ++j) angles[j] = 0.17*static_cast<double>(j+1);
    circuit.add(IdentityGate(t)).x(t,-7).z(t,13).f(t).add(DiagonalGate(t,angles));
    circuit.add(CSUMGate::mixed(2,0)).add(ControlledPhaseGate(0,2));
    if (shape[0]==shape[2]) circuit.add(SwapGate(0,2));
    const auto joint = shape[2]*shape[0];
    std::vector<C> matrix(joint*joint);
    for (std::size_t j = 0; j < joint; ++j)
        matrix[((j+1)%joint)*joint+j] = std::polar(1.0,0.31*static_cast<double>(j));
    circuit.add(MatrixGate({2,0},joint,matrix).controlled_by(1,1));
    const auto output = circuit.run(input);
    emit(output.amplitudes());
    const auto restored = circuit.inverse().run(output);
    emit(restored.amplitudes());
    for (std::size_t i = 0; i < input.size(); ++i)
        if (!(std::abs(input.amplitude(i)-restored.amplitude(i)) < 1e-12))
            throw std::runtime_error("Inverse property failed");

    // A logical target just beyond the register must fail without any write.
    auto rejected = output;
    try {
        FGate(reg.size()).apply(rejected);
        throw std::runtime_error("Invalid wire accepted");
    } catch (const std::out_of_range&) {
        if (!std::equal(output.amplitudes().begin(),output.amplitudes().end(),
                        rejected.amplitudes().begin()))
            throw std::runtime_error("Rejected operation mutated state");
    }
    const Distribution marginal(output,{2,0});
    for (auto p : marginal.probabilities()) std::cout << p << ' ';
    std::cout << '\n';
    auto projected = output;
    std::cout << collapse(projected,{2,0},{1,0}) << '\n';
    emit(projected.amplitudes());
    const auto rho = reduced_density(output,{2,0});
    std::vector<C> entries;
    for (std::size_t i = 0; i < joint; ++i)
        for (std::size_t j = 0; j < joint; ++j) entries.push_back(rho(i,j));
    emit(entries);
    const auto cut = schmidt(output,{2,0});
    for (auto s : cut.coefficients) std::cout << s << ' ';
    std::cout << '\n' << von_neumann_entropy(rho) << ' ' << entanglement_entropy(output,{2,0}) << '\n';

    if (shape == Wires{2,2,2}) {
        QuantumCircuit q(reg);
        q.add(qubit::y(t)).add(qubit::h(t)).add(qubit::s(t)).add(qubit::t(t))
         .add(qubit::phase(t,-0.23)).add(qubit::rx(t,0.47)).add(qubit::ry(t,-0.81))
         .add(qubit::rz(t,1.37)).csum(0,2).add(ControlledPhaseGate(2,1))
         .add(SwapGate(1,0)).add(qubit::h(2).controlled_by(0,1));
        emit(q.run(input).amplitudes());
    }
}

void drift(std::size_t d, Engine& rng) {
    auto state = random_state(QuantumRegister({d}),rng);
    const auto initial = state;
    const FGate f(0);
    double peak = 0;
    for (int step = 1; step <= 10000; ++step) {
        f.apply(state);
        const double delta = std::abs(state.norm_squared()-1);
        if (!std::isfinite(delta)) throw std::runtime_error("Nonfinite drift");
        peak = std::max(peak,delta);
        if (step==100 || step==1000 || step==10000) {
            double error = 0;
            for (std::size_t j = 0; j < d; ++j)
                error = std::max(error,std::abs(state.amplitude(j)-initial.amplitude(j)));
            std::cout << d << ' ' << step << ' ' << peak << ' ' << error << '\n';
            if (peak > 1e-10 || error > 1e-10) throw std::runtime_error("Drift limit");
        }
    }
}
} // namespace

int main() {
    std::cout << std::setprecision(17);
    Engine rng(20261229);
    for (const Wires& shape : {Wires{2,2,2},Wires{3,3,3},Wires{2,3,4},Wires{5,2,3}})
        for (std::size_t t = 0; t < 3; ++t)
            for (int repeat = 0; repeat < 8; ++repeat) trial(shape,t,rng);
    for (std::size_t d : {2u,3u,5u,7u}) drift(d,rng);
    const auto counts = Distribution(bell(3),{0}).sample(rng,60000);
    for (std::size_t j = 0; j < 3; ++j) std::cout << counts.at({j}) << ' ';
    std::cout << '\n';
    for (std::size_t d = 2; d <= 6; ++d) {
        const auto input = random_state(QuantumRegister({d}),rng);
        const auto shot = protocols::teleport(input,rng);
        emit(input.amplitudes());
        std::cout << shot.classical[0] << ' ' << shot.classical[1] << '\n';
        emit(shot.receiver.amplitudes());
    }
}
