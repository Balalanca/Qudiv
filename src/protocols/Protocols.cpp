#include <qudiv/Protocols.hpp>
#include <qudiv/Analysis.hpp>
#include <qudiv/gates/FGate.hpp>
#include <qudiv/gates/MultiQudit.hpp>
#include <algorithm>
#include <stdexcept>

namespace qudiv::protocols {
namespace {
void require_bits(const Outcome& bits) {
    if (bits.size() < 2 || std::any_of(bits.begin(),bits.end(),[](auto b){ return b > 1; }))
        throw std::invalid_argument("Expected at least two binary digits");
}

std::int64_t power(std::size_t digit) {
    // All callers have already validated a register of dimension >= (digit+1)^2.
    return static_cast<std::int64_t>(digit);
}
} // namespace

StateVector encode_bits(const Outcome& bits) {
    require_bits(bits);
    const auto n = bits.size();
    auto shared = ghz(n);
    QuantumCircuit send(shared.getRegister());
    send.z(0,power(n == 2 ? bits.front() : bits.back()));
    for (std::size_t i = 0; i < n-1; ++i)
        send.x(i,power(n == 2 ? bits.back() : bits[i]));
    return send.run(shared);
}

StateVector decode_bits(const StateVector& signal) {
    const auto& reg = signal.getRegister();
    if (reg.size() < 2) throw std::invalid_argument("Expected a qubit pair or larger register");
    QuantumCircuit prepare(reg);
    prepare.f(0);
    for (std::size_t i = 0; i < reg.size(); ++i) {
        if (reg.dimension(i) != 2) throw std::invalid_argument("Expected qubits");
        if (i != 0) prepare.csum(0,i);
    }
    return prepare.inverse().run(signal);
}

Outcome recover_bits(const Outcome& wires) {
    require_bits(wires);
    if (wires.size() == 2) return wires;
    Outcome bits{wires.back()};
    for (std::size_t i = 1; i < wires.size()-1; ++i)
        bits.push_back(wires.back() ^ wires[i]);
    bits.push_back(wires.front());
    return bits;
}

StateVector encode_pair(std::size_t d, std::size_t shift, std::size_t phase) {
    QuantumCircuit send({d,d});
    if (shift >= d || phase >= d) throw std::out_of_range("Message outside alphabet");
    return send.z(0,power(phase)).x(0,power(shift)).run(bell(d));
}

StateVector decode_pair(const StateVector& signal) {
    const auto& reg = signal.getRegister();
    if (reg.size() != 2 || reg.dimension(0) != reg.dimension(1))
        throw std::invalid_argument("Expected two equal dimensions");
    return QuantumCircuit(reg).add(CSUMGate(1,0).adjoint()).add(FGate(1).adjoint()).run(signal);
}

Teleportation teleport(const StateVector& input, Engine& rng) {
    if (input.getRegister().size() != 1) throw std::invalid_argument("Expected one input qudit");
    const auto d = input.getRegister().dimension(0);
    const QuantumRegister reg({d,d,d});
    std::vector<StateVector::Amplitude> data(reg.total_dimension());
    for (std::size_t i = 0; i < d; ++i) data[i*d*d] = input.amplitude(i);
    const StateVector initial(reg,data);

    // Input, Alice's half, Bob's half. The measurement (a,b) leaves X^b Z^-a |psi>.
    QuantumCircuit prepare(reg);
    prepare.f(1).csum(1,2).add(CSUMGate(0,1).adjoint()).add(FGate(0).adjoint());
    ShotCircuit program(reg);
    program.append(prepare).measure({0}).measure({1});
    for (std::size_t k = 1; k < d; ++k)
        program.if_equal(1,{k},QuantumCircuit(reg).x(2,-power(k)));
    for (std::size_t k = 1; k < d; ++k)
        program.if_equal(0,{k},QuantumCircuit(reg).z(2,power(k)));
    const auto shot = program.run(initial,rng);
    const auto a = shot.records[0][0];
    const auto b = shot.records[1][0];
    const auto slice = shot.state.amplitudes().subspan((a*d+b)*d,d);
    return {{a,b},StateVector(input.getRegister(),{slice.begin(),slice.end()})};
}
} // namespace qudiv::protocols
