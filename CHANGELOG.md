# Changelog

## Unreleased · Phase 11

- Added optional Python bindings, NumPy snapshots, wheel and source builds, native parity tests and two executable notebooks.

## Unreleased · Phase 10

- Reused phase factors in Fourier, clock and controlled-phase operations. Added in-place dimension-two Fourier and clock paths.
- Added an optional benchmark, before and after results, and 72 reference checks at dimensions 16 and 31. Clock and controlled phase can now use temporary storage linear in the target dimension.

## Phase 9

- Added seeded native property checks, NumPy and Qiskit reference comparisons, a frozen ideal message manifest and a numerical drift report.
- Added Linux Release reference validation. The library API and normalization policy are unchanged.

## Phase 8

- Added standard, qudit and asymmetric GHZ dense coding with a reproducible 214-case comparison, measured teleportation and four-level Grover search.
- Added 5,511 checks, three executable examples and a protocol call in the installed consumer.

## Phase 7

- Added basis, Bell and GHZ states, pure-state comparisons, density matrices, partial trace, Schmidt decomposition and entropy in bits.
- Added a private build dependency on checksum-pinned Eigen 3.4.0, 1,233 checks, a qutrit analysis example and installed-consumer coverage.

## Phase 6

- Added Distribution, seeded histograms, partial and full projection, and ShotCircuit for independent executions with measurement records and conditional unitary blocks.
- Added 682 checks and a qutrit correction example. Existing gate and circuit APIs are unchanged.

## Phase 5

- Added QuantumCircuit, StateVectorSimulator, shape-aware validation, chronological composition, adjoint inversion and dependency depth.
- Added 366 circuit checks and a qutrit example. Extended the installed consumer to execute a circuit.
- Rebuild consumers for the new Gate virtual methods. Existing built-in gate calls remain valid.

## Phase 4

- Added generalized CSUM and its inverse, mixed addition, controlled phase and equal-dimensional SWAP.
- Extended MatrixGate with ordered joint targets and a single explicit control condition.
- Added a qutrit entanglement example, an installed consumer check and 3,516 assertions.

## Phase 3

- Added signed X/Z powers, inverse Fourier and owning adjoints. Custom Gate subclasses now require adjoint().
- Added identity, phase vectors, validated row-major matrix gates and eight qubit factories.
- Added six examples, installed-package checks and 4,553 assertions. See the [gate reference](docs/GATES.md).

## Phase 2

- Adopted the [MIT License](LICENSE) and included it in CMake installations.
- Split the Visual Studio test application into a C++20 static library, tests and examples. Added install/export support and CI.
- Fixed gate assertion aggregation and member initialization order. Added a Fourier header guard.
- Centralized register indexing, validated state replacement, compensated norm measurement and ordered gate targets.
- Reused local slices for X, Z and positive Fourier. Added reference checks and five examples.
- See the [migration notes](docs/CHECKPOINT.md) for source compatibility.

## Phase 1 baseline

Register and pure-state foundations, local X/Z/F and 100 checks at e65e684.
