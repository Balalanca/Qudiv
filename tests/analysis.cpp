#include "test_utils.hpp"
#include <qudiv/Analysis.hpp>
#include <limits>
#include <numbers>

namespace qudiv::testing {
void Suite::analysis() {
    using C = StateVector::Amplitude;
    const QuantumRegister reg({2,3,2});
    const auto ket = basis(reg,{1,2,0});
    check(ket.amplitude(10)==C{1}, "mixed basis");
    const auto rotated = StateVector(reg, [] {
        std::vector<C> data(12);
        data[10] = C{0,-1};
        return data;
    }());
    check(inner_product(ket,rotated)==C{0,-1}, "bra conjugation");
    check(ket.amplitude(10)!=rotated.amplitude(10) && equivalent(ket,rotated), "global phase");
    check(!equivalent(ket,basis(reg,{0,2,0})), "distinct rays");
    check(!equivalent(ket,bell()), "shape mismatch");
    check(approximately_equal(entanglement_entropy(ket),0), "product entropy");
    check(schmidt(ket).rank()==1, "product rank");
    check(approximately_equal(fidelity(bell(),basis(QuantumRegister({2,2}),{0,0})),0.5),
          "squared fidelity");
    for (std::size_t d : {2u,3u,4u,5u}) {
        const double dim = static_cast<double>(d);
        std::vector<StateVector> states;
        for (std::size_t a = 0; a < d; ++a) {
            for (std::size_t b = 0; b < d; ++b) {
                auto pair = bell(d,a,b);
                check(approximately_equal(pair.norm_squared(),1), "Bell norm");
                for (std::size_t j = 0; j < d; ++j) {
                    const double theta = 2*std::numbers::pi*static_cast<double>(a*j)/dim;
                    check(complex_equal(pair.amplitude(j*d+(j+b)%d),
                                        std::polar(1/std::sqrt(dim),theta)), "Bell label convention");
                }
                for (const auto& other : states)
                    check(overlap(pair,other)<1e-12, "orthogonal Bell basis");
                const auto local = partial_trace(pair,{0});
                check(schmidt(pair).rank()==d, "maximal rank");
                check(approximately_equal(entanglement_entropy(pair),std::log2(dim)), "Bell entropy");
                for (double p : local.eigenvalues())
                    check(approximately_equal(p,1/dim), "uniform local spectrum");
                states.push_back(pair);
            }
        }
        const auto cat = ghz(3,d);
        check(approximately_equal(cat.norm_squared(),1), "GHZ norm");
        for (std::size_t j = 0; j < d; ++j)
            check(complex_equal(cat.amplitude(j*(d*d+d+1)),1/std::sqrt(dim)), "GHZ support");
        check(approximately_equal(entanglement_entropy(cat,{2,0}),std::log2(dim)), "GHZ cut");
        check(approximately_equal(von_neumann_entropy(partial_trace(cat,{1})),std::log2(dim)),
              "classical GHZ mixture");
    }

    // Independent tensor contraction on a complex, asymmetric 2 x 3 x 2 state.
    std::vector<C> data;
    double norm = 0;
    for (int i = 0; i < 12; ++i) {
        data.emplace_back(i-5,(i*i+3)%7);
        norm += std::norm(data.back());
    }
    for (auto& z : data) z /= std::sqrt(norm);
    StateVector psi(reg,data);
    const auto full = density(psi);
    const auto rho = reduced_density(psi,{2,0});
    const auto natural = partial_trace(psi,{1});
    const auto sv = schmidt(psi,{2,0});
    auto flat = [](std::size_t a, std::size_t b) { return 6*(a%2)+2*b+a/2; };
    C trace{};
    for (std::size_t i = 0; i < 4; ++i) {
        trace += rho(i,i);
        for (std::size_t j = 0; j < 4; ++j) {
            C expected{};
            for (std::size_t k = 0; k < 3; ++k) {
                const auto term = data[flat(i,k)]*std::conj(data[flat(j,k)]);
                expected += term;
                check(complex_equal(full(flat(i,k),flat(j,k)),term), "outer product");
            }
            check(complex_equal(rho(i,j),expected), "ordered contraction");
            check(complex_equal(natural(2*(i%2)+i/2,2*(j%2)+j/2),expected), "trace order");
            check(complex_equal(rho(i,j),std::conj(rho(j,i))), "Hermitian");
        }
        for (std::size_t j = 0; j < 3; ++j) {
            C entry{};
            for (std::size_t k = 0; k < sv.coefficients.size(); ++k)
                entry += sv.coefficients[k]*sv.left[k][i]*sv.right[k][j];
            check(complex_equal(entry,data[flat(i,j)]), "complex Schmidt reconstruction");
        }
    }
    check(complex_equal(trace,1), "trace one");
    for (double p : rho.eigenvalues()) check(p >= -1e-12, "positive semidefinite");
    check(approximately_equal(entanglement_entropy(psi,{1}),von_neumann_entropy(rho)), "dual spectra");
    check(complex_equal(partial_trace(psi,{0,1,2})(0,0),1), "scalar trace");
    const StateVector unequal(QuantumRegister({2,2}),{0.6,0,0,C{0,0.8}});
    check(approximately_equal(entanglement_entropy(unequal),
                              -0.36*std::log2(0.36)-0.64*std::log2(0.64)), "binary entropy");
    check(schmidt(unequal).rank(0.7)==1, "absolute cutoff");
    check_throws<std::invalid_argument>([&]{ sv.rank(-1); }, "negative cutoff");
    check_throws<std::invalid_argument>([&]{ equivalent(ket,ket,std::numeric_limits<double>::infinity()); }, "infinite tolerance");
    check_throws<std::invalid_argument>([&]{ inner_product(ket,bell()); }, "incompatible");
    check_throws<std::invalid_argument>([&]{ partial_trace(ket,{0,0}); }, "duplicate");
    check_throws<std::out_of_range>([&]{ reduced_density(ket,{3}); }, "bad wire");
    check_throws<std::out_of_range>([&]{ rho(4,0); }, "bad row");
    check_throws<std::invalid_argument>([&]{ schmidt(ket,{}); }, "empty partition");
    check_throws<std::invalid_argument>([&]{ schmidt(ket,{0,1,2}); }, "full partition");
    check_throws<std::invalid_argument>([]{ ghz(1); }, "one party");
    check_throws<std::out_of_range>([]{ bell(2,2); }, "bad Bell index");
}
} // namespace qudiv
