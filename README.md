# Qudiv

Qudiv is a C++20 statevector library for finite-dimensional quantum systems by Victor Militaru. A qubit, a qutrit and a four-level system can share one register with 24 complex amplitudes. Local gates use each subsystem's own dimension.

The motivation comes from my University of Pavia thesis [Generalized Superdense Coding in Higher-Dimensional and Multipartite Quantum Systems](https://github.com/Balalanca/Generalized-Superdense-Coding) ([PDF](https://github.com/Balalanca/Generalized-Superdense-Coding/blob/main/thesis/compiled.pdf)). The thesis uses generalized shift and phase operators to encode messages. Qudiv currently implements those local operators and the positive-exponent Fourier transform. Qudiv reproduced [all 214 ideal messages](docs/PROTOCOLS.md) in the thesis reconstruction.

## Phase 11 · Python bindings

From a checkout with a C++20 compiler run `python -m pip install .`. See the [Python guide and notebooks](docs/PYTHON.md) for setup and NumPy ownership.

```python
import qudiv as q
state = q.QuantumCircuit([3, 3]).f(0).csum(0, 1).run()
print(state.probabilities())
```

### Supported operations

- Checked mixed-radix indexing and metadata independent of state storage
- Pure states in contiguous complex double precision, with validated initialization and replacement
- Signed powers of X and Z, Fourier and its inverse, identity and configurable diagonal phases
- Validated row-major local unitary matrices and owning adjoints
- Qubit Y, H, S, T, phase and X/Y/Z rotations on dimension-two targets
- CSUM, explicit mixed addition, controlled phase, SWAP and ordered joint matrices with optional basis-value control
- [Reusable circuits](docs/CIRCUITS.md) with composition, inversion, operation inspection and logical depth
- [Born probabilities, seeded sampling and projective measurement](docs/MEASUREMENT.md) with classical feedback in [shot circuits](examples/measurement.cpp)
- [Basis, Bell and GHZ preparation, fidelity, partial traces, Schmidt decomposition and entropy](docs/ANALYSIS.md) with a [qutrit example](examples/analysis.cpp)
- [Dense coding](examples/dense_coding.cpp), [qudit teleportation](examples/teleportation.cpp) and [four-level Grover search](examples/grover.cpp)
- Installable static library, eighteen [examples](examples) and 16,945 numerical and API checks

[Kernel benchmarks](docs/PERFORMANCE.md) cover local gates, circuits, measurement and reduced states. Enable them with `-DQUDIV_BUILD_BENCHMARKS=ON`.

Storage scales with the product of dimensions. The direct Fourier kernel takes quadratic work per local slice. Qiskit circuit exchange remains planned. [Independent validation](docs/VALIDATION.md) compares small circuits against NumPy and Qiskit. Repeated Fourier gates can exceed the measurement normalization tolerance at large depths.

Build a [qutrit circuit](examples/circuit.cpp) with `qudiv::QuantumCircuit pair({3,3})`, append `pair.f(0).csum(0,1)` and call `pair.run()`. Restore the input with `pair.inverse().run(output)` where output is the returned state.

Try [entangling two qutrits across a spectator qubit](examples/entangle.cpp). See the [gate reference](docs/GATES.md) for definitions, adjoints, validation and the migration for custom subclasses. Try [signed powers](examples/powers.cpp), [Fourier inversion](examples/inverse_fourier.cpp), [phases](examples/phases.cpp), [user matrices](examples/matrix.cpp), [rotations](examples/rotations.cpp) and [mixed targets](examples/mixed_gates.cpp).

## Build and test

Use CMake 3.23+, a C++20 compiler and standard library, and Ninja for the presets. CMake downloads checksum-pinned Eigen 3.4.0 for private numerical kernels. For an offline build pass `-DFETCHCONTENT_SOURCE_DIR_EIGEN=/absolute/path/to/eigen-3.4.0` pointing to the unpacked [source archive](docs/ANALYSIS.md#numerical-backend). Installed consumers need no Eigen headers. On Windows run these commands from an x64 Visual Studio developer shell with Desktop development with C++ and CMake tools installed. On Linux use GCC or Clang with Ninja. On macOS use Apple Clang and Ninja.

```sh
cmake --preset debug
cmake --build --preset debug
ctest --preset debug
cmake --preset release
cmake --build --preset release
ctest --preset release
cmake --install build/release --prefix build/package
```

Open the folder in Visual Studio or VS Code with CMake Tools. See [Contributing](CONTRIBUTING.md) for the legacy project migration. Without Ninja use the default generator, for example on Windows with Visual Studio.

```sh
cmake -S . -B build/vs
cmake --build build/vs --config Release
ctest --test-dir build/vs -C Release --output-on-failure
```

Tests and examples default to on for a top-level build and off as a subproject. Set `-DQUDIV_BUILD_TESTS=OFF -DQUDIV_BUILD_EXAMPLES=OFF` at configure time for just the library.

## Use the installed package

Set `CMAKE_PREFIX_PATH` to the absolute installation prefix when configuring the consuming project. Match the configuration and compiler ABI used to build the library.

```cmake
cmake_minimum_required(VERSION 3.23)
project(MySimulation LANGUAGES CXX)
find_package(Qudiv CONFIG REQUIRED)
add_executable(sim main.cpp)
target_link_libraries(sim PRIVATE Qudiv::qudiv)
```

```cpp
#include <qudiv/gates/XGate.hpp>
#include <qudiv/gates/ZGate.hpp>
#include <iostream>

int main() {
    qudiv::StateVector state(qudiv::QuantumRegister({2, 3, 4}));
    qudiv::XGate(1).apply(state);
    qudiv::ZGate(1).apply(state);
    std::cout << state.amplitude(4) << '\n'; // exp(2 pi i / 3) on |0,1,0>
}
```

A standalone [consumer](tests/consumer) exercises installation. From the Qudiv root in PowerShell, after the release install above, run

```powershell
cmake -S tests/consumer -B build/use -G Ninja -DCMAKE_BUILD_TYPE=Release "-DCMAKE_PREFIX_PATH=$PWD/build/package"
cmake --build build/use
ctest --test-dir build/use --output-on-failure
```

[Conventions](docs/CONVENTIONS.md) · [Architecture and validation checkpoint](docs/CHECKPOINT.md) · [Roadmap](docs/ROADMAP.md) · [Changelog](CHANGELOG.md)

## Licence

Qudiv is distributed under the [MIT License](LICENSE). Copyright © 2026 Victor Militaru.
