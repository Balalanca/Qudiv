# Qudiv development roadmap

Checked items describe implemented work. Phases 1–11 are complete. Each subsequent phase needs separate authorization. The future v1.0.0 milestone depends on validation and a distribution decision.

## 1. Mathematical foundations · complete

- [x] Define mixed registers with overflow checks and normalized pure states.
- [x] Implement local generalized X, Z and positive Fourier.
- [x] Establish 100 baseline numerical and validation checks.

## 2. Core architecture and engineering foundations · complete

- [x] Separate public headers, implementation, tests, documentation and examples.
- [x] Build, export, install and consume the C++20 package.
- [x] Centralize mixed-radix indexing and protect state storage.
- [x] Validate ordered targets and share local traversal.
- [x] Exercise original tests, independent references, failure propagation and cross-platform CI.
- [x] Record conventions, migration and the [handoff](CHECKPOINT.md).
- [x] Author review and merge.

## 3. Generalized quantum gate system · complete

- [x] Specify local operator dimensions, parameter domains and adjoint semantics.
- [x] Derive power and inverse identities for X, Z and F with the documented signs.
- [x] Define validation rules for additional local unitary matrices before implementing them.
- [x] Compare each extension with explicit small matrices and inverse round trips.

- [x] Implement signed X/Z, inverse Fourier, identity, diagonal and matrix operations.
- [x] Add qubit conveniences, rejection tests, examples and [gate documentation](GATES.md).

## 4. Multi-qudit and entangling operations · complete

- [x] Implement CSUM, inverse, explicit mixed addition, controlled phase and equal-radix SWAP.
- [x] Add ordered joint matrices and explicit control conditions.

- [x] Define control and target roles and compatible dimensions.
- [x] Derive controlled addition, its inverse and nonadjacent traversal.
- [x] Validate spectator digits and entanglement on small registers.

## 5. Quantum circuit abstraction · complete

- [x] Decide operation ownership, register shape checks and sequencing.
- [x] Implement execution and composition with direct-application reference tests.

- [x] Add insertion, inspection, operation counts, dependency depth and adjoint inversion.
- [x] Validate mixed input shapes and copy/move semantics in the [circuit API](CIRCUITS.md).

## 6. Quantum measurement and probability · complete

- [x] Derive exact marginal probabilities and output ordering.
- [x] Add seeded sampling and partial collapse with zero-probability safeguards.
- [x] Check normalization and distribution error statistically.
- [x] Execute [mid-circuit measurements and conditional blocks](MEASUREMENT.md).

## 7. Entanglement and quantum-state analysis · complete

- [x] Construct generalized Bell and GHZ references and define fidelity conventions.
- [x] Derive density matrices, partial trace and reduced states.
- [x] Check [Schmidt spectra](ANALYSIS.md) and entropy against analytic examples.

## 8. Quantum information protocols · complete

- [x] Implement standard, higher-dimensional and multipartite [dense coding](PROTOCOLS.md).
- [x] Derive standard and generalized teleportation corrections.
- [x] Verify all four marked levels in a Grover search.

## 9. Scientific and mathematical validation · complete

- [x] Freeze a provenance-labelled manifest of the thesis reconstruction's 214 ideal cases.
- [x] Extend the Phase 8 comparisons with independent validation across the simulator.
- [x] Publish discrepancies, [tolerance studies](VALIDATION.md) and reproducibility instructions separately from historical hardware results.

## 10. Performance engineering · complete

- [x] [Benchmark](PERFORMANCE.md) memory, locality and throughput across dimensions and target positions.
- [x] Profile before optimizing, then recheck numerical error and regressions.

## 11. Python bindings · complete

- [x] Specify ownership, exceptions and NumPy layout for safe state exchange.
- [x] Verify native parity and two [Jupyter examples](PYTHON.md). Colab setup is supplied but unverified.

## 12. Qiskit interoperability · next, planned

- [ ] Document supported encodings, tensor order and unsupported shapes.
- [ ] Validate conversions and gate semantics on the common subset.

## 13. Documentation, packaging and public release · planned

- [ ] Review API stability, licensing and platform requirements with the author.
- [ ] Publish installation guides, API reference and reproducible tutorials.
- [ ] Test clean package installations before tagging v1.0.0.

## Optional extensions beyond the milestones

- [ ] Evaluate accelerated kernels only after profiling and precision studies.
- [ ] Consider additional framework adapters where a faithful mapping exists.
