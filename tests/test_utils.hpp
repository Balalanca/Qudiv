#pragma once
#include <cmath>
#include <complex>
#include <exception>
#include <iostream>
#include <source_location>
#include <stdexcept>
#include <string>

namespace qudiv::testing {

// One context per process. No assertion depends on debug-only assert().
class Suite {
    int passed = 0;
    int failed = 0;

    void check(bool ok, const std::string& name,
               std::source_location where = std::source_location::current()) {
        if (ok) {
            ++passed;
        } else {
            ++failed;
            std::cerr << where.file_name() << ':' << where.line() << " [FAIL] " << name << '\n';
        }
    }

    template<class Exception, class Function>
    void check_throws(Function operation, const std::string& name,
                      std::source_location where = std::source_location::current()) {
        try {
            operation();
            check(false, name + " (no exception)", where);
        } catch (const Exception&) {
            check(true, name, where);
        } catch (const std::exception& e) {
            check(false, name + " (wrong exception) " + e.what(), where);
        }
    }

    static bool approximately_equal(double a, double b) {
        return std::abs(a - b) < 1e-12;
    }

    static bool complex_equal(std::complex<double> a, std::complex<double> b) {
        return approximately_equal(a.real(), b.real()) && approximately_equal(a.imag(), b.imag());
    }

public:
    void run_register_tests();
    void run_statevector_tests();
    void testGates();
    void architecture();
    void reference();
    void local_gates();
    void multi_qudit();
    void circuits();
    void measurement();
    void analysis();
    void protocols();

    int result() const {
        std::cout << "Passed: " << passed << " Failed: " << failed << '\n';
        return failed == 0 && passed > 0 ? 0 : 1;
    }
};
} // namespace qudiv::testing
