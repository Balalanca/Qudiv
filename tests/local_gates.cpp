#include "test_utils.hpp"
#include <qudiv/gates/FGate.hpp>
#include <qudiv/gates/IdentityGate.hpp>
#include <qudiv/gates/Qubit.hpp>
#include <qudiv/gates/XGate.hpp>
#include <qudiv/gates/ZGate.hpp>
#include <algorithm>
#include <array>
#include <cstdint>
#include <limits>
#include <numbers>
#include <random>

namespace qudiv::testing {
namespace {
using A = StateVector::Amplitude;
using Data = std::vector<A>;
using Index = std::size_t;
using Power = std::int64_t;
constexpr auto pi = std::numbers::pi;
constexpr A i{0,1};

Data random_state(Index n, std::mt19937& engine) {
    std::uniform_real_distribution<double> draw(-1,1);
    Data data(n);
    double norm = 0;
    for (auto& z : data) {
        z = {draw(engine), draw(engine)};
        norm += std::norm(z);
    }
    for (auto& z : data) z /= std::sqrt(norm);
    return data;
}

bool near(const StateVector& actual, const Data& expected, A factor = 1.0) {
    if (actual.size() != expected.size()) return false;
    for (Index k = 0; k < expected.size(); ++k)
        if (!(std::abs(actual.amplitude(k) - factor * expected[k]) <= 1e-12)) return false;
    return true;
}

Data transformed(const Gate& gate, StateVector state) {
    gate.apply(state);
    return {state.amplitudes().begin(), state.amplitudes().end()};
}

// Explicit tensor rows. Prefix and suffix sizes are supplied by the test,
// independently of register strides or the implementation's slice iterator.
Data reference_rows(const Data& in, Index d, Index suffix, const Data& u, bool inverse) {
    Data out(in.size());
    for (Index row = 0; row < in.size(); ++row) {
        for (Index col = 0; col < in.size(); ++col) {
            if (row / (d*suffix) != col / (d*suffix) || row % suffix != col % suffix) continue;
            const auto r = (row / suffix) % d, c = (col / suffix) % d;
            out[row] += (inverse ? std::conj(u[c*d+r]) : u[r*d+c]) * in[col];
        }
    }
    return out;
}

Index reduced(Power n, Index dimension) {
    const auto d = static_cast<Power>(dimension); // Only small reference dimensions.
    return static_cast<Index>((n % d + d) % d);
}

struct Layout {
    std::vector<Index> dims;
    Index target, suffix;
};

std::array<Layout,3> layouts(Index d) {
    return {Layout{{d,3,2},0,6}, Layout{{3,d,2},1,2}, Layout{{3,2,d},2,1}};
}
} // namespace

void Suite::local_gates() {
    std::mt19937 engine(3107);
    auto verify = [&](const Gate& gate, const QuantumRegister& reg, const Data& input,
                      Index suffix, const Data& matrix, const std::string& label) {
        const auto d = reg.dimension(gate.targets().front());
        const auto inverse = gate.adjoint();
        StateVector forward(reg, input), backward(reg, input);
        gate.apply(forward);
        inverse->apply(backward);
        check(near(forward, reference_rows(input,d,suffix,matrix,false)), label + " U");
        check(near(backward, reference_rows(input,d,suffix,matrix,true)), label + " U dagger");
        check(approximately_equal(forward.norm_squared(),1) &&
              approximately_equal(backward.norm_squared(),1), label + " norm");
        inverse->apply(forward);
        gate.apply(backward);
        check(near(forward,input), label + " U dagger U");
        check(near(backward,input), label + " U U dagger");
        inverse->adjoint()->apply(forward);
        check(near(forward,reference_rows(input,d,suffix,matrix,false)), label + " double adjoint");
    };

    // Exercise both halves of the root table and the even midpoint on strided data.
    std::mt19937 table_engine(1010);
    for (Index d : {16u,31u}) {
        Data transform(d*d), clock(d*d);
        const auto size = static_cast<double>(d);
        for (Index j = 0; j < d; ++j) {
            clock[j*d+j] = std::polar(1.0,-6*pi*static_cast<double>(j)/size);
            for (Index k = 0; k < d; ++k)
                transform[k*d+j] = std::polar(1/std::sqrt(size),2*pi*static_cast<double>(k*j)/size);
        }
        for (const auto& layout : layouts(d)) {
            const QuantumRegister reg(layout.dims);
            const auto input = random_state(reg.total_dimension(),table_engine);
            verify(FGate(layout.target),reg,input,layout.suffix,transform,"large Fourier");
            verify(ZGate(layout.target,-3),reg,input,layout.suffix,clock,"large clock");
        }
    }

    for (Index d : {2u,3u,4u,5u,6u,7u}) {
        const auto dim = static_cast<Power>(d);
        const double size = static_cast<double>(d);
        const A omega = std::exp(i * (2*pi/size));
        Data roots(d,1.0), identity(d*d), fourier(d*d), shift(d*d), diagonal(d*d);
        std::vector<double> angles(d);
        for (Index j = 1; j < d; ++j) roots[j] = omega * roots[j-1];
        for (Index j = 0; j < d; ++j) {
            identity[j*d+j] = 1.0;
            shift[((j+1)%d)*d+j] = 1.0;
            angles[j] = 0.13 - 0.57 * static_cast<double>(j);
            diagonal[j*d+j] = std::exp(i * angles[j]);
            for (Index k = 0; k < d; ++k)
                fourier[k*d+j] = roots[(k*j)%d] / std::sqrt(size);
        }

        // A random Householder reflection times a diagonal unitary gives
        // a complex, generally nonsymmetric matrix with known orthogonality.
        const auto v = random_state(d,engine);
        Data random(d*d);
        for (Index k = 0; k < d; ++k)
            for (Index j = 0; j < d; ++j)
                random[k*d+j] = (identity[k*d+j] - 2.0*v[k]*std::conj(v[j])) * diagonal[j*d+j];

        for (const auto& [dims,t,suffix] : layouts(d)) {
            const QuantumRegister reg(dims);
            const auto input = random_state(reg.total_dimension(),engine);
            const auto tag = " d=" + std::to_string(d) + " t=" + std::to_string(t);
            auto test = [&](const Gate& gate, const Data& matrix, const std::string& name) {
                verify(gate,reg,input,suffix,matrix,name + tag);
            };
            test(IdentityGate(t),identity,"I");
            test(DiagonalGate(t,std::vector<double>(d)),identity,"zero phases");
            test(DiagonalGate(t,angles),diagonal,"diagonal");
            const auto phased = transformed(DiagonalGate(t,angles),StateVector(reg,input));
            for (Index k = 0; k < input.size(); ++k)
                check(approximately_equal(std::abs(input[k]),std::abs(phased[k])), "magnitude" + tag);
            test(MatrixGate(t,d,identity),identity,"matrix I");
            test(MatrixGate(t,d,shift),shift,"matrix X");
            test(MatrixGate(t,d,fourier),fourier,"matrix F");
            test(MatrixGate(t,d,random),random,"matrix random");
            test(FGate(t),fourier,"F");
            StateVector f(reg,input);
            FGate(t).apply(f);
            FGate(t).apply(f);
            Data reversal(d*d);
            for (Index j = 0; j < d; ++j) reversal[((d-j)%d)*d+j] = 1.0;
            check(near(f,reference_rows(input,d,suffix,reversal,false)), "F squared" + tag);
            FGate(t).apply(f);
            FGate(t).apply(f);
            check(near(f,input),"F fourth" + tag);

            for (Power n : std::array<Power,11>{0,1,-1,2,-3,dim,-dim,2*dim+3,-5*dim-2,
                    std::numeric_limits<Power>::min(),std::numeric_limits<Power>::max()}) {
                const auto p = reduced(n,d);
                Data x(d*d), z(d*d);
                for (Index j = 0; j < d; ++j) {
                    x[((j+p)%d)*d+j] = 1.0;
                    z[j*d+j] = roots[(j*p)%d];
                }
                const auto label = std::to_string(n);
                test(XGate(t,n),x,"X " + label);
                test(ZGate(t,n),z,"Z " + label);
                StateVector zx(reg,input), xz(reg,input);
                const Power b = -dim-2;
                XGate(t,n).apply(zx);
                ZGate(t,b).apply(zx);
                ZGate(t,b).apply(xz);
                check(near(zx,transformed(XGate(t,n),xz),roots[(p*reduced(b,d))%d]),
                      "powered Weyl " + label + tag);
            }
            auto compose = [&]<class G>() {
                StateVector a(reg,input);
                G(t,-7).apply(a);
                G(t,11).apply(a);
                check(near(a,transformed(G(t,4),StateVector(reg,input))),"composition" + tag);
            };
            compose.operator()<XGate>();
            compose.operator()<ZGate>();
        }
    }

    const double theta = 0.73;
    const auto plus = std::exp(i*(theta/2)), minus = std::conj(plus);
    const auto c = (plus+minus)/2.0, b = (plus-minus)/(2.0*i);
    const double h = std::sqrt(0.5);
    for (const auto& [dims,t,suffix] : layouts(2)) {
        const QuantumRegister reg(dims);
        auto test = [&](const Gate& gate, const Data& matrix, const std::string& name) {
            verify(gate,reg,random_state(reg.total_dimension(),engine),suffix,matrix,name);
            for (Index j = 0; j < 2; ++j) {
                Data basis(reg.total_dimension());
                basis[j*suffix] = 1.0;
                verify(gate,reg,basis,suffix,matrix,name + " basis " + std::to_string(j));
            }
        };
        test(qubit::y(t),{0.0,-i,i,0.0},"Y");
        test(qubit::h(t),{h,h,h,-h},"H");
        test(qubit::s(t),{1.0,0.0,0.0,i},"S");
        test(qubit::t(t),{1.0,0.0,0.0,A{h,h}},"T");
        test(qubit::phase(t,theta),{1.0,0.0,0.0,plus*plus},"P");
        test(qubit::rx(t,theta),{c,-i*b,-i*b,c},"Rx");
        test(qubit::ry(t,theta),{c,-b,b,c},"Ry");
        test(qubit::rz(t,theta),{minus,0.0,0.0,plus},"Rz");
        const auto input = random_state(reg.total_dimension(),engine);
        StateVector state(reg,input);
        qubit::phase(t,theta).apply(state);
        check(near(state,transformed(qubit::rz(t,theta),StateVector(reg,input)),plus),
              "P(theta) = exp(i theta/2) Rz(theta)");
        StateVector hadamard(reg,input);
        qubit::h(t).apply(hadamard);
        check(near(hadamard,transformed(FGate(t),StateVector(reg,input))),"H equals F2");
        auto rotation = [&](auto make) {
            StateVector r(reg,input);
            make(t,2*pi).apply(r);
            check(near(r,input,-1.0),"2 pi rotation gives minus identity");
            make(t,2*pi).apply(r);
            check(near(r,input),"4 pi rotation gives identity");
            make(t,theta).apply(r);
            make(t,-theta).apply(r);
            check(near(r,input),"opposite angles cancel");
        };
        rotation(qubit::rx);
        rotation(qubit::ry);
        rotation(qubit::rz);
    }

    const QuantumRegister reg({2,3});
    const auto input = random_state(6,engine);
    StateVector state(reg,input);
    auto reject = [&](auto operation, const std::string& name) {
        check_throws<std::invalid_argument>(operation,name);
        check(std::equal(input.begin(),input.end(),state.amplitudes().begin()),name + " unchanged");
    };
    auto wrong = [&](const Gate& gate) {
        reject([&]{ gate.apply(state); },"target mismatch");
        reject([&]{ gate.adjoint()->apply(state); },"inverse target mismatch");
    };
    wrong(qubit::y(1));
    wrong(qubit::h(1));
    wrong(qubit::s(1));
    wrong(qubit::t(1));
    wrong(qubit::phase(1,theta));
    wrong(qubit::rx(1,theta));
    wrong(qubit::ry(1,theta));
    wrong(qubit::rz(1,theta));
    wrong(DiagonalGate(0,{0,1,2}));
    wrong(MatrixGate(1,2,{1,0,0,1}));
    check_throws<std::out_of_range>([&]{ IdentityGate(2).apply(state); },"bad identity target");
    check_throws<std::out_of_range>([&]{ XGate(2,0).apply(state); },"bad zero power target");
    reject([]{ DiagonalGate(0,{}); },"empty phases");
    reject([]{ DiagonalGate(0,{1}); },"single phase");
    reject([]{ MatrixGate(0,0,{}); },"empty matrix");
    reject([]{ MatrixGate(0,1,{1}); },"dimension one");
    reject([]{ MatrixGate(0,std::numeric_limits<Index>::max(),{1}); },"dimension overflow");
    reject([]{ MatrixGate(0,2,{1,0,0}); },"short matrix");
    reject([]{ MatrixGate(0,2,{1,0,0,1,0}); },"long matrix");
    reject([]{ MatrixGate(0,2,{1,1,0,0}); },"parallel unit columns");
    reject([]{ MatrixGate(0,2,{1,0,0,1e308}); },"overflow in Gram matrix");
    reject([]{ MatrixGate(0,2,{1,0,0,1+1e-11}); },"outside tolerance");
    MatrixGate(0,2,{1,0,0,1+1e-13}).apply(state);
    check(state.amplitude(3) != input[3],"near-unitary matrix retained without correction");
    state.assign_amplitudes(input);
    for (double bad : {std::numeric_limits<double>::quiet_NaN(),std::numeric_limits<double>::infinity()}) {
        reject([&]{ MatrixGate(0,2,{1,bad,0,1}); },"nonfinite real");
        reject([&]{ MatrixGate(0,2,{1,A{0,bad},0,1}); },"nonfinite imaginary");
        reject([&]{ DiagonalGate(0,{0,bad}); },"nonfinite phase");
        reject([&]{ qubit::phase(0,bad); },"invalid P");
        reject([&]{ qubit::rx(0,bad); },"invalid Rx");
        reject([&]{ qubit::ry(0,bad); },"invalid Ry");
        reject([&]{ qubit::rz(0,bad); },"invalid Rz");
    }
    Data supplied{0,1,1,0};
    auto owned = MatrixGate(0,2,supplied).adjoint();
    supplied.assign(4,0);
    owned->apply(state);
    check(near(state,transformed(XGate(0),StateVector(reg,input))),"adjoint outlives gate and input");
}
} // namespace qudiv::testing
