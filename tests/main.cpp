#include "test_utils.hpp"
#include <string_view>

int main(int argc, char** argv) {
    qudiv::testing::Suite suite;
    const std::string_view group = argc == 2 ? argv[1] : "all";
    if (group == "all" || group == "legacy") {
        suite.run_register_tests();
        suite.run_statevector_tests();
        suite.testGates();
    }
    if (group == "all" || group == "architecture") suite.architecture();
    if (group == "all" || group == "reference") suite.reference();
    if (group == "all" || group == "local_gates") suite.local_gates();
    if (group == "all" || group == "multi_qudit") suite.multi_qudit();
    if (group == "all" || group == "circuits") suite.circuits();
    if (group == "all" || group == "measurement") suite.measurement();
    if (group == "all" || group == "analysis") suite.analysis();
    if (group == "all" || group == "protocols") suite.protocols();
    return suite.result();
}
