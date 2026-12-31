cmake_minimum_required(VERSION 3.23)
project(Qudiv LANGUAGES CXX)
include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

option(QUDIV_BUILD_TESTS "Build Qudiv tests" ${PROJECT_IS_TOP_LEVEL})
option(QUDIV_BUILD_EXAMPLES "Build Qudiv examples" ${PROJECT_IS_TOP_LEVEL})
set(CMAKE_CXX_EXTENSIONS OFF)

function(qudiv_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /permissive- /utf-8)
    elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Wconversion)
    endif()
endfunction()

include(FetchContent)
if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()
FetchContent_Declare(eigen
    URL https://gitlab.com/libeigen/eigen/-/archive/3.4.0/eigen-3.4.0.tar.bz2
    URL_HASH SHA256=b4c198460eba6f28d34894e3a5710998818515104d6e74e5cc331ce31e46e626
    SOURCE_SUBDIR qudiv_headers_only)
FetchContent_MakeAvailable(eigen)

add_library(qudiv STATIC
    src/core/Analysis.cpp src/protocols/Protocols.cpp
    src/circuit/Measurement.cpp src/circuit/QuantumCircuit.cpp src/circuit/StateVectorSimulator.cpp
    src/core/QuantumRegister.cpp src/core/StateVector.cpp
    src/gates/Gate.cpp src/gates/XGate.cpp src/gates/ZGate.cpp src/gates/FGate.cpp
    src/gates/DiagonalGate.cpp src/gates/MatrixGate.cpp src/gates/Qubit.cpp
    src/gates/MultiQudit.cpp)
add_library(Qudiv::qudiv ALIAS qudiv)
target_compile_features(qudiv PUBLIC cxx_std_20)
target_include_directories(qudiv PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)
qudiv_warnings(qudiv)
target_include_directories(qudiv SYSTEM PRIVATE "${eigen_SOURCE_DIR}")
target_compile_definitions(qudiv PRIVATE EIGEN_MPL2_ONLY)
if(MSVC)
    target_compile_options(qudiv PRIVATE /bigobj)
endif()
install(FILES "${eigen_SOURCE_DIR}/COPYING.MPL2" "${eigen_SOURCE_DIR}/COPYING.BSD"
    DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/Qudiv/Eigen)

if(QUDIV_BUILD_TESTS)
    enable_testing()
    add_executable(validation_probe validation/probe.cpp)
    target_link_libraries(validation_probe PRIVATE Qudiv::qudiv)
    qudiv_warnings(validation_probe)
    add_test(NAME numerical_properties COMMAND validation_probe)
    add_executable(qudiv_tests tests/main.cpp tests/test_register.cpp
        tests/test_stateVector.cpp tests/test_gates.cpp tests/architecture.cpp tests/reference.cpp
        tests/local_gates.cpp tests/multi_qudit.cpp tests/circuits.cpp tests/measurement.cpp tests/analysis.cpp tests/protocols.cpp)
    target_link_libraries(qudiv_tests PRIVATE Qudiv::qudiv)
    qudiv_warnings(qudiv_tests)
    foreach(group IN ITEMS legacy architecture reference local_gates multi_qudit circuits measurement analysis protocols)
        add_test(NAME ${group} COMMAND qudiv_tests ${group})
    endforeach()
endif()

if(QUDIV_BUILD_EXAMPLES)
    foreach(example IN ITEMS mixed initialize shift_phase fourier local
            powers inverse_fourier phases matrix rotations mixed_gates entangle circuit measurement analysis dense_coding teleportation grover)
        add_executable(${example} examples/${example}.cpp)
        target_link_libraries(${example} PRIVATE Qudiv::qudiv)
        qudiv_warnings(${example})
        if(QUDIV_BUILD_TESTS)
            add_test(NAME example_${example} COMMAND ${example})
        endif()
    endforeach()
endif()

set(package_dir "${CMAKE_INSTALL_LIBDIR}/cmake/Qudiv")
install(TARGETS qudiv EXPORT QudivTargets ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})
install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(EXPORT QudivTargets NAMESPACE Qudiv:: DESTINATION ${package_dir})
configure_package_config_file(cmake/QudivConfig.cmake.in
    "${CMAKE_CURRENT_BINARY_DIR}/QudivConfig.cmake" INSTALL_DESTINATION ${package_dir})
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/QudivConfig.cmake" DESTINATION ${package_dir})
install(FILES LICENSE DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/Qudiv)

option(QUDIV_BUILD_BENCHMARKS "Build single-threaded kernel benchmarks" OFF)
if(QUDIV_BUILD_BENCHMARKS)
    add_executable(qudiv_bench benchmarks/kernels.cpp)
    target_link_libraries(qudiv_bench PRIVATE Qudiv::qudiv)
    qudiv_warnings(qudiv_bench)
endif()

option(QUDIV_BUILD_PYTHON "Build the optional Python module" OFF)
if(QUDIV_BUILD_PYTHON)
    find_package(Python 3.10 REQUIRED COMPONENTS Interpreter Development.Module)
    find_package(pybind11 3 CONFIG REQUIRED)
    set_target_properties(qudiv PROPERTIES POSITION_INDEPENDENT_CODE ON)
    pybind11_add_module(_native NO_EXTRAS python/bindings.cpp)
    target_link_libraries(_native PRIVATE Qudiv::qudiv)
    if(MSVC)
        target_compile_options(_native PRIVATE /bigobj /utf-8)
    endif()
    install(TARGETS _native LIBRARY DESTINATION qudiv COMPONENT python
            RUNTIME DESTINATION qudiv COMPONENT python)
    install(FILES "${eigen_SOURCE_DIR}/COPYING.MPL2" "${eigen_SOURCE_DIR}/COPYING.BSD"
            DESTINATION qudiv/licenses/Eigen COMPONENT python)
endif()
