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

add_library(qudiv STATIC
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

if(QUDIV_BUILD_TESTS)
    enable_testing()
    add_executable(qudiv_tests tests/main.cpp tests/test_register.cpp
        tests/test_stateVector.cpp tests/test_gates.cpp tests/architecture.cpp tests/reference.cpp
        tests/local_gates.cpp tests/multi_qudit.cpp tests/circuits.cpp tests/measurement.cpp)
    target_link_libraries(qudiv_tests PRIVATE Qudiv::qudiv)
    qudiv_warnings(qudiv_tests)
    foreach(group IN ITEMS legacy architecture reference local_gates multi_qudit circuits measurement)
        add_test(NAME ${group} COMMAND qudiv_tests ${group})
    endforeach()
endif()

if(QUDIV_BUILD_EXAMPLES)
    foreach(example IN ITEMS mixed initialize shift_phase fourier local
            powers inverse_fourier phases matrix rotations mixed_gates entangle circuit measurement)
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
