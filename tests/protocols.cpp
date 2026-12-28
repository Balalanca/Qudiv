#include "test_utils.hpp"
#include <qudiv/Protocols.hpp>
#include <qudiv/Analysis.hpp>
#include <set>

namespace qudiv::testing {
void Suite::protocols() {
    using namespace qudiv::protocols;
    Engine rng(1848);
    for (std::size_t n = 2; n <= 6; ++n) {
        const QuantumRegister reg(Wires(n,2));
        for (std::size_t i = 0; i < reg.total_dimension(); ++i) {
            Outcome msg(n);
            reg.coordinates(i,msg);
            const auto wires = Distribution(decode_bits(encode_bits(msg))).sample(rng);
            Outcome expected = msg;
            if (n > 2) {
                expected[0] = msg.back();
                expected.back() = msg[0];
                for (std::size_t j = 1; j < n-1; ++j) expected[j] ^= msg[0];
            }
            check(wires==expected,"raw binary syndrome");
            check(recover_bits(wires)==msg,"binary message");
        }
    }
    for (std::size_t d = 2; d <= 6; ++d) {
        for (std::size_t m = 0; m < d; ++m)
            for (std::size_t n = 0; n < d; ++n) {
                const auto decoded = decode_pair(encode_pair(d,m,n));
                check(complex_equal(decoded.amplitude(m*d+n),1),"decoded Weyl amplitude");
            }
        const QuantumRegister reg({d});
        std::set<Outcome> outcomes;
        std::normal_distribution<double> normal;
        for (std::size_t i = 0; i < 512; ++i) {
            std::vector<StateVector::Amplitude> values(d);
            double norm = 0;
            for (auto& value : values) {
                value = {normal(rng),normal(rng)};
                norm += std::norm(value);
            }
            for (auto& value : values) value /= std::sqrt(norm);
            const StateVector input(reg,values);
            const auto shot = teleport(input,rng);
            outcomes.insert(shot.classical);
            check(approximately_equal(fidelity(input,shot.receiver),1),"conditional fidelity");
            check(equivalent(input,shot.receiver),"complex recovery");
        }
        check(outcomes.size()==d*d,"all correction branches exercised");
        Engine a(77), b(77);
        for (std::size_t j = 0; j < d; ++j) {
            const auto input = basis(reg,{j});
            const auto shot = teleport(input,a);
            check(shot.classical==teleport(input,b).classical,"seeded teleportation");
            check(complex_equal(shot.receiver.amplitude(j),1),"basis recovery");
        }
    }
    check_throws<std::invalid_argument>([]{ encode_bits({1}); },"short word");
    check_throws<std::invalid_argument>([]{ recover_bits({1,2}); },"nonbinary syndrome");
    check_throws<std::out_of_range>([]{ encode_pair(3,3,0); },"bad shift");
    check_throws<std::out_of_range>([]{ encode_pair(3,0,3); },"bad phase");
    check_throws<std::invalid_argument>([]{ decode_bits(bell(3)); },"qubit decoder");
    check_throws<std::invalid_argument>([]{ decode_pair(ghz()); },"pair decoder");
    check_throws<std::invalid_argument>([]{ decode_pair(StateVector(QuantumRegister({2,3}))); },"unequal dimensions");
    check_throws<std::invalid_argument>([&]{ teleport(bell(),rng); },"composite input");
}
} // namespace qudiv::testing
