#include <qudiv/Analysis.hpp>
#include <qudiv/Protocols.hpp>
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <numbers>
#include <string>

namespace {
using namespace qudiv;
using namespace qudiv::protocols;

std::string label(const Outcome& digits, bool pair) {
    if (pair) return "\"(" + std::to_string(digits[0]) + ", " + std::to_string(digits[1]) + ")\"";
    std::string bits;
    for (auto digit : digits) bits += std::to_string(digit);
    return bits;
}

// Independent analytic signal in the thesis tensor order.
StateVector reference(const QuantumRegister& reg, const Outcome& msg, bool pair) {
    std::vector<StateVector::Amplitude> data(reg.total_dimension());
    if (pair) {
        const auto d = reg.dimension(0);
        const double dim = static_cast<double>(d);
        for (std::size_t j = 0; j < d; ++j) {
            const double angle = 2*std::numbers::pi*static_cast<double>(msg[1]*j)/dim;
            data[((j+msg[0])%d)*d+j] = std::polar(1/std::sqrt(dim),angle);
        }
    } else {
        const bool standard = msg.size()==2;
        const auto phase = standard ? msg.front() : msg.back();
        std::size_t first = 0;
        for (std::size_t i = 0; i < msg.size()-1; ++i)
            first = 2*first + (standard ? msg.back() : msg[i]);
        data[2*first] = 1/std::sqrt(2.0);
        data[data.size()-1-2*first] = (phase ? -1 : 1)/std::sqrt(2.0);
    }
    return StateVector(reg,data);
}

bool verify(std::size_t size, bool pair) {
    const QuantumRegister reg(pair ? Wires{size,size} : Wires(size,2));
    std::vector<StateVector> signals;
    bool ok = true;
    for (std::size_t i = 0; i < reg.total_dimension(); ++i) {
        Outcome msg(reg.size()), wires(reg.size());
        reg.coordinates(i,msg);
        auto signal = pair ? encode_pair(size,msg[0],msg[1]) : encode_bits(msg);
        const auto ref = reference(reg,msg,pair);
        const double alignment = overlap(signal,ref);
        double error = 0, cross = 0;
        for (std::size_t j = 0; j < signal.size(); ++j)
            error = std::max(error,std::abs(signal.amplitude(j)-ref.amplitude(j)));
        for (const auto& other : signals) cross = std::max(cross,overlap(signal,other));
        const Distribution dist(pair ? decode_pair(signal) : decode_bits(signal));
        const auto& p = dist.probabilities();
        const auto peak = std::max_element(p.begin(),p.end());
        reg.coordinates(static_cast<std::size_t>(peak-p.begin()),wires);
        const auto decoded = pair ? wires : recover_bits(wires);
        const bool pass = decoded==msg && std::abs(*peak-1)<1e-12 && error<1e-12 &&
                          std::abs(alignment-1)<1e-12 && cross<1e-12;
        std::cout << (pair ? "qudit" : size==2 ? "standard" : "GHZ") << ',' << size << ','
                  << label(msg,pair) << ',' << label(wires,pair) << ',' << label(decoded,pair)
                  << ',' << *peak << ',' << (pass ? "PASS" : "FAIL") << ',' << alignment
                  << ',' << cross << ',' << error << '\n';
        ok = ok && pass;
        signals.push_back(std::move(signal));
    }
    return ok;
}
} // namespace

int main() {
    std::cout << std::setprecision(17)
              << "family,size,message,wire_outcome,decoded,probability,result,overlap,cross,amplitude_error\n";
    bool ok = verify(2,false);
    for (std::size_t d = 2; d <= 6; ++d) ok = verify(d,true) && ok;
    for (std::size_t n = 3; n <= 6; ++n) ok = verify(n,false) && ok;
    return ok ? 0 : 1;
}
