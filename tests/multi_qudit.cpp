#include "test_utils.hpp"
#include <qudiv/gates/MultiQudit.hpp>
#include <qudiv/gates/FGate.hpp>
#include <qudiv/gates/Qubit.hpp>
#include <algorithm>
#include <array>
#include <numbers>

namespace qudiv::testing {
namespace {
using Index = std::size_t;
using A = StateVector::Amplitude;
using Data = std::vector<A>;
using Digits = std::array<Index,3>;

Index flatten(Digits digits, Digits dims) {
    return (digits[0]*dims[1] + digits[1])*dims[2] + digits[2];
}

std::vector<Digits> enumerate(Digits dims) {
    std::vector<Digits> basis;
    for (Index a = 0; a < dims[0]; ++a)
        for (Index b = 0; b < dims[1]; ++b)
            for (Index c = 0; c < dims[2]; ++c)
                basis.push_back({a,b,c});
    return basis;
}

bool same(const StateVector& state, const Data& expected, double tolerance = 1e-12) {
    for (Index p = 0; p < expected.size(); ++p)
        if (!(std::abs(state.amplitude(p)-expected[p]) <= tolerance)) return false;
    return state.size() == expected.size();
}

A root(Index exponent, Index d) {
    const auto angle = 2.0 * std::numbers::pi * static_cast<double>(exponent) / static_cast<double>(d);
    return {std::cos(angle),std::sin(angle)};
}

Data complex_input(Index n) {
    Data input(n);
    double norm = 0;
    for (Index j = 0; j < n; ++j) {
        const auto x = static_cast<double>(j);
        input[j] = {x+1, 0.3-x*x};
        norm += std::norm(input[j]);
    }
    for (auto& z : input) z /= std::sqrt(norm);
    return input;
}
} // namespace

void Suite::multi_qudit() {
    for (auto dims : {Digits{2,3,2}, Digits{3,2,3}, Digits{4,2,4}}) {
        const QuantumRegister reg({dims[0],dims[1],dims[2]});
        const auto basis = enumerate(dims);
        const auto n = basis.size();
        for (Index c = 0; c < 3; ++c) {
            for (Index t = 0; t < 3; ++t) {
                if (c == t) continue;
                const auto d = dims[t];
                for (auto digits : basis) {
                    const auto a = digits[c], b = digits[t];
                    const auto p = flatten(digits,dims);
                    const auto tag = " input " + std::to_string(p) + " control " +
                                     std::to_string(c) + " target " + std::to_string(t);
                    Data input(n);
                    input[p] = 1.0;
                    auto verify = [&](const Gate& gate, Digits out, A phase, const std::string& label,
                                      double tolerance = 0.0) {
                        Data expected(n);
                        expected[flatten(out,dims)] = phase;
                        StateVector state(reg,input);
                        gate.apply(state);
                        check(same(state,expected,tolerance),label + tag);
                        gate.adjoint()->apply(state);
                        check(same(state,input,tolerance),label + " round trip" + tag);
                    };
                    auto shifted = digits;
                    shifted[t] = (a+b)%d;
                    verify(CSUMGate::mixed(c,t),shifted,1,"mixed addition");
                    verify(ControlledPhaseGate(c,t),digits,root(a*b,d),"controlled phase",1e-12);
                    if (dims[c] == d) {
                        if (d == 2) shifted[t] = a ^ b;
                        verify(CSUMGate(c,t),shifted,1,d == 2 ? "CNOT" : "CSUM");
                        shifted[t] = (b+d-a)%d;
                        verify(*CSUMGate(c,t).adjoint(),shifted,1,"inverse CSUM");
                        auto swapped = digits;
                        std::swap(swapped[c],swapped[t]);
                        verify(SwapGate(c,t),swapped,1,"SWAP");
                    }
                    if (d == 2) {
                        for (Index value = 0; value < dims[c]; ++value) {
                            auto result = digits;
                            if (a == value) result[t] = 1-b;
                            const A phase = a == value ? A{0,b == 0 ? 1.0 : -1.0} : A{1};
                            verify(qubit::y(t).controlled_by(c,value),result,phase,"conditional Y");
                        }
                    }
                }
            }
        }
    }

    // Independent tensor rows for both target orders and for a three-digit permutation.
    const Digits dims{2,3,3};
    const auto basis = enumerate(dims);
    const QuantumRegister reg({2,3,3});
    const auto input = complex_input(basis.size());
    for (const auto& order : {std::vector<Index>{0,2}, {2,0}, {2,0,1}}) {
        const Index d = order.size() == 2 ? 6 : 18;
        Data matrix(d*d);
        for (Index k = 0; k < d; ++k)
            for (Index j = 0; j < d; ++j)
                matrix[k*d+j] = root((k*j+j)%d,d) / std::sqrt(static_cast<double>(d));
        const MatrixGate joint(order,d,matrix);
        auto local = [&](Digits v) {
            Index index = 0;
            for (auto t : order) index = index*dims[t]+v[t];
            return index;
        };
        auto exercise = [&](const Gate& gate, bool conditional, const Data& in) {
            Data expected(in.size());
            for (Index row = 0; row < in.size(); ++row) {
                if (conditional && basis[row][1] != 2) {
                    expected[row] = in[row];
                    continue;
                }
                for (Index col = 0; col < in.size(); ++col) {
                    if (order.size() == 2 && basis[row][1] != basis[col][1]) continue;
                    expected[row] += matrix[local(basis[row])*d+local(basis[col])] * in[col];
                }
            }
            StateVector state(reg,in);
            gate.apply(state);
            check(same(state,expected),"ordered joint matrix reference");
            check(approximately_equal(state.norm_squared(),1),"joint norm");
            gate.adjoint()->apply(state);
            check(same(state,in),"joint adjoint");
        };
        for (Index p = 0; p <= input.size(); ++p) {
            Data in = input;
            if (p < input.size()) {
                in.assign(input.size(),0);
                in[p] = 1;
            }
            exercise(joint,false,in);
            if (order.size() == 2) exercise(joint.controlled_by(1,2),true,in);
        }
    }

    // A spectator separates the two qudits. Equal nonzero Schmidt weights certify entanglement.
    for (Index d : {2u,3u,4u}) {
        StateVector pair(QuantumRegister({d,2,d}));
        FGate(2).apply(pair);
        CSUMGate(2,0).apply(pair);
        Data expected(pair.size());
        for (Index a = 0; a < d; ++a) expected[a*2*d+a] = 1/std::sqrt(static_cast<double>(d));
        check(same(pair,expected),"maximally entangled pair with spectator");
        check(approximately_equal(pair.norm_squared(),1),"pair norm");
    }

    StateVector state(reg,input);
    auto invalid = [&](auto operation, const std::string& name) {
        check_throws<std::invalid_argument>(operation,name);
        check(same(state,input,0),name + " preserved state");
    };
    invalid([&]{ CSUMGate(0,1).apply(state); },"unequal CSUM");
    invalid([&]{ SwapGate(1,0).apply(state); },"unequal swap");
    invalid([&]{ CSUMGate(1,1).apply(state); },"duplicate CSUM");
    invalid([&]{ ControlledPhaseGate(1,1).apply(state); },"duplicate phase");
    invalid([&]{ qubit::h(0).controlled_by(0,0).apply(state); },"overlap");
    invalid([&]{ qubit::h(1).controlled_by(0,0).apply(state); },"bad target dimension");
    invalid([&]{ qubit::h(0).controlled_by(1,1).controlled_by(2,0).apply(state); },"second control");
    invalid([&]{ MatrixGate({0,0},2,{1,0,0,1}).apply(state); },"duplicate joint target");
    invalid([&]{ MatrixGate({0,1},2,{1,0,0,1}).apply(state); },"wrong joint product");
    invalid([&]{ MatrixGate({0,2},6,Data(36)).apply(state); },"nonunitary joint matrix");
    check_throws<std::out_of_range>([&]{ CSUMGate(3,1).apply(state); },"bad control");
    check_throws<std::out_of_range>([&]{ SwapGate(0,3).apply(state); },"bad target");
    check_throws<std::out_of_range>([&]{ qubit::h(0).controlled_by(2,3).apply(state); },"bad value");
    check_throws<std::out_of_range>([&]{ MatrixGate({0,3},2,{1,0,0,1}).apply(state); },"bad joint index");
    check(same(state,input,0),"invalid indices preserve state");
}

} // namespace qudiv::testing
