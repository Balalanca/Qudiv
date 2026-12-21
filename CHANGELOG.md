# Changelog

## Unreleased · Phase 3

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
