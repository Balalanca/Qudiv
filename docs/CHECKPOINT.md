# Phase 11 handoff · Python bindings

2026-12-31 local development on codex/phase-11-python from Phase 10 main 3de023a (nine green jobs). Resolve the milestone with `git log -1 --format=%H --grep="^feat: expose native simulation engine through Python and NumPy bindings"`. Check [Actions](https://github.com/Balalanca/Qudiv/actions) by branch and SHA for all nine jobs before integration and again on main.

The [Python guide](PYTHON.md) covers installation, API, memory ownership and reproduction. The optional module wraps the existing engine without changing C++ interfaces. Copies protect state invariants at a memory cost. Existing floating-point and state size limits remain. No release, package upload or licensing change.

Windows MSVC Debug and Release each passed 28 CTest entries including 18 examples, 16,945 assertions, the installed consumer and [reference validation](VALIDATION.md) including 214 messages. CPython 3.13.5 passed 19 pytest cases, 96 native comparisons and two local Jupyter notebooks using the wheel built from source distribution with preinstalled build requirements. Linux GCC Release CI adds isolated packaging and Python checks. Other Python versions and Google Colab remain unverified.

Phase 12 starts by defining the supported qubit import/export subset for Qiskit, including wire reversal, classical order, global phase and explicit rejection of unsupported features. The existing Qiskit oracle only checks numerical results.

# Phase 10 handoff · performance engineering

Completed 2026-12-30 local time from Phase 9 main 84200c6 on codex/phase-10-performance. Resolve the milestone with `git log -1 --format=%H --grep="^perf: optimize statevector kernels and establish reproducible benchmarks"`. See [CI history](https://github.com/Balalanca/Qudiv/actions) by SHA for Windows MSVC, Apple Clang, Linux GCC and Clang and sanitizer status. All nine branch jobs are required before integration. Phase 9 main passed all nine on attempt five.

The [report](PERFORMANCE.md) includes paired timings, profiler rationale, memory tradeoffs, drift and commands. Root tables and qubit specializations preserve the public API and mathematical signs. Measured 32-gate speedups ranged from 3.56× to 4.87×. Larger systems remain uncharacterized. Some long sequences still exceed measurement tolerance.

Release baseline passed 16,873 assertions. Local MSVC x64 Debug and Release with warnings as errors passed 16,945 assertions including 72 new checks, 28/28 CTest entries including eighteen examples, installed consumer 1/1 and the [NumPy and Qiskit suite](VALIDATION.md) including all 214 thesis cases.

Next is Phase 11. Begin with native Python bindings, ownership and NumPy layout. Preserve the C++ package and validation paths. MIT unchanged. No release or package publication approved.

# Phase 9 handoff · scientific validation

Completed 2026-12-29 local time from Phase 8 main 161e081 on codex/phase-09-validation. Resolve the milestone with `git log -1 --format=%H --grep="^test: establish comprehensive scientific and numerical validation suite"`. Check [Actions](https://github.com/Balalanca/Qudiv/actions) by SHA for Windows MSVC, Apple Clang, Linux GCC and Clang and sanitizer results. Integration requires all nine branch jobs. Phase 8 main passed all nine.

The [validation report](VALIDATION.md) includes commands, tolerances, actual error maxima and conventions. Native Release baseline and final MSVC x64 Debug and Release runs passed 16,873 existing assertions. Final builds with warnings as errors passed 28/28 CTest entries including eighteen examples and the new property probe, plus the installed consumer (1/1). Both builds passed the separate validation driver for 96 seeded trials including 24 Qiskit comparisons, five teleportation inputs and 214 ideal messages. The test tools introduce no public library dependency.

Repeated Fourier transforms exceeded the state acceptance tolerance in some 10,000-step runs. Preserve raw drift measurements. Next is Phase 10. Establish an unoptimized performance baseline before profiling initialization, locality and gate kernels. Recheck numerical results after each change. No release or package approval. MIT unchanged.

# Phase 8 handoff · quantum information protocols

Completed 2026-12-28 local time from Phase 7 main 9957ccc on codex/phase-08-protocols. Resolve this milestone with `git log -1 --format=%H --grep="^feat: reproduce thesis protocols and implement quantum teleportation examples"`. The [CI history](https://github.com/Balalanca/Qudiv/actions) tracks branch and main by SHA across Windows MSVC, Apple Clang, Linux GCC and Clang and Linux sanitizers. Integration requires all nine branch jobs. Phase 7 main passed all nine after a runner retry.

[Protocols and reproduction report](PROTOCOLS.md) documents the separate high-level API, Alice-side Weyl encoding, GHZ syndrome map and measured teleportation corrections. Debug and Release reproduced all 214 reference messages and wire labels. Maximum probability difference from the reconstruction was 4.44e-16. Ideal simulation only. The exhaustive comparison stores a complete basis and teleportation needs d³ amplitudes.

Release baseline passed 11,362 checks. MSVC x64 Debug and Release with warnings as errors each passed 16,873 checks including 5,511 new assertions, all 27 CTest entries (nine suites and eighteen examples), and the installed consumer (1/1). Follow the [build guide](../README.md) and report commands to repeat. The seeded teleportation study covered every correction outcome for dimensions 2 through 6.

Next is Phase 9. Begin independent simulator validation and freeze the provenance of the 214 ideal cases. Keep hardware results separate. MIT unchanged. No release or package approval.

# Phase 7 handoff · entanglement and state analysis

Completed 2026-12-26 local time from Phase 6 main 8eec650 on codex/phase-07-state-analysis. Resolve the implementation with `git log -1 --format=%H --grep="^feat: add entangled state preparation and quantum information analysis"`. See [CI history](https://github.com/Balalanca/Qudiv/actions) by SHA for Windows MSVC, Apple Clang, Linux GCC and Clang and sanitizer status. All nine branch jobs are required before integration.

[State analysis](ANALYSIS.md) uses positive phase and second-wire shift for Bell labels, ordered pure-state contractions for partial traces, squared overlap for fidelity and entropy in bits. Private Eigen 3.4.0 headers provide SVD and Hermitian spectra. Dense matrices have quadratic storage costs and near-zero Schmidt coefficients are sensitive to precision. No mixed-state dynamics.

MSVC x64 Release baseline passed 10,129 assertions. Debug and Release with warnings as errors each passed 11,362 checks, all 23 CTest entries (eight suites, fifteen examples) and the separate installed consumer (1/1). Follow the [build guide](../README.md) and run `ctest --preset release -R analysis -V`. The 1,233 new checks cover dimensions 2 through 5, complex Schmidt reconstruction, independent mixed-radix contractions, analytic entropy, positivity and invalid inputs.

Next is Phase 8. Review the thesis conventions and start with all four standard dense-coding messages. No release or package approval. The MIT licence for Qudiv remains unchanged.

# Phase 6 handoff · measurement and probability

Completed 2026-12-24 local time from Phase 5 main 2729323 on codex/phase-06-measurement. Resolve the implementation with `git log -1 --format=%H --grep="^feat: implement measurement, probability distributions and shot execution"`. Check the [Actions runs](https://github.com/Balalanca/Qudiv/actions) at that SHA for branch and main status. Integration requires all nine jobs covering Windows MSVC, macOS Apple Clang, Linux GCC and Clang plus Linux sanitizers.

[Measurement](MEASUREMENT.md) separates immutable probability snapshots from destructive projection. ShotCircuit wraps unitary blocks with chronological records and exact digit predicates. Tensor order follows [conventions](CONVENTIONS.md). Dense state copies, finite CDF resolution and computational-basis-only measurement limit scope.

The Release baseline passed 9,447 assertions. Local x64 MSVC Debug and Release with warnings as errors each passed 10,129 assertions, 21/21 CTest entries (seven suites and fourteen examples), and 1/1 installed consumer. Follow the [build guide](../README.md) and run `ctest --preset release -R measurement -V`. The 682 new checks include analytic complex projections, mixed-radix labels, invalid input, seeded replay, correlated pairs and 20,000 fixed-distribution samples per dimension 2, 3 and 5 with seven binomial standard deviations of tolerance.

Next is Phase 7. Start with generalized Bell and GHZ references and fidelity conventions, then reduced states and entanglement analysis. No release or package publication approved. MIT unchanged.

# Phase 5 handoff · quantum circuits

Completed 2026-12-23 local time on `codex/phase-05-quantum-circuit` from Phase 4 main `12a7839`. Resolve the milestone SHA with `git log -1 --format=%H --grep="^feat: introduce quantum circuit construction and execution engine"`. The [workflow history](https://github.com/Balalanca/Qudiv/actions) records branch and main results by commit. Require all nine jobs before integration. No release or licence change.

## Decisions and evidence

[QuantumCircuit](CIRCUITS.md) stores immutable gate objects in independently editable lists. Gate::validate now checks target and shape constraints for direct application and circuit insertion. Exact register shape includes ordered radices. A separate StateVectorSimulator executes the sequence. Inversion checks unitarity, reverses order and takes adjoints. Depth accounts for control and target dependencies. All shipped gates are unitary. Measurement remains pending. Custom gate authors must keep shared objects logically immutable and declare dimension constraints and irreversibility. Rebuild downstream binaries for the new Gate virtual interface.

The Phase 4 Release baseline passed 9,081 checks. MSVC x64 Debug and Release with warnings as errors each passed 9,447 assertions including 366 circuit checks, 19/19 CTest entries (six suites and thirteen examples) and the separate installed consumer (1/1). The circuit guide program ran against the installed Release package. Follow [build instructions](../README.md) and run `ctest --preset release -R circuits -V`. The independent check enumerates 108 basis inputs across (d,2,d) for d from 2 through 5, comparing complex amplitudes to the analytic Fourier, CSUM and Z action within 1e-12. Additional tests cover ownership, shapes, ordering, composition, depth, inverse recovery and rejection of an irreversible test probe.

The runner is sequential and retains exponential state storage. No measurement, sampling or hardware scheduling. Next session starts Phase 6 with exact full and marginal probabilities, requested digit order, seeded sampling, partial collapse and zero-probability handling. Keep irreversible operations out of inversion and check the private milestone requirements before coding. No outstanding approval for internal development. Publication requires approval.

---

# Historical Phase 4 handoff · multi-qudit operations

Completed 2026-12-22 local time from main `860247e` on `codex/phase-04-multi-qudit`. Resolve the implementation SHA with `git log -1 --format=%H --grep="^feat: add controlled, entangling and general multi-qudit operations"`. Check the [CI history](https://github.com/Balalanca/Qudiv/actions) at that SHA for verification on Windows, Linux and macOS and Linux ASan/UBSan. Integration requires a passing branch run. MIT unchanged. No pending release authorization has been assumed.

## Implementation and validation

Read [joint conventions](CONVENTIONS.md#joint-operations) and [gate reference](GATES.md#multi-qudit-operations). CSUM shares the X permutation kernel and implements inverse subtraction. Equal-radix checks guard CSUM and SWAP. Mixed addition is explicit. Controlled phase uses the target radix. MatrixGate generalizes row-major validation to the joint dimension. Ordered offsets gather nonadjacent inputs and a slice buffer delays writes until all outputs are known. One optional equality control shares the immutable operator. No dense controlled expansion or change to public amplitude access.

MSVC x64 Release baseline passed 5,565 assertions. Debug and Release with warnings as errors each passed 9,081 assertions, 17/17 CTest entries (five suites and twelve examples) and the separate installed consumer (1/1). Follow the [build instructions](../README.md) and run `ctest --preset release -R multi_qudit -V` for the 3,516 new assertions. They cover exhaustive small basis permutations, CNOT, inverse, explicit controls, mixed phases, spectator preservation, joint tensor row references in both orders, entangled states and rejection without mutation. Permutations use exact comparisons. Complex comparisons allow absolute error of 1e-12.

Limits include one control condition per matrix, cubic validation in joint dimension and exponential state storage. No unequal-dimension SWAP. No public release. The next session begins Phase 5, QuantumCircuit. Specify register shape validation, operation ownership and copying, append order, execution from an existing state, composition, inverse sequencing, inspection and logical depth before implementation.

---

# Historical Phase 3 handoff

The branch `codex/phase-03-generalized-gates` started at clean main `dbbca2d`. Both remote and local main included Phase 2 commit `9db5e8a` via merge `a51ddfb`. The initial Release run reproduced all 1,012 assertions and five examples. No release is part of this phase.

## Implementation and compatibility

Read [GATES.md](GATES.md) for all signatures, examples, validation and complexity, and [CONVENTIONS.md](CONVENTIONS.md) for signs and basis order. XGate and ZGate now accept optional signed 64-bit powers. The shift follows permutation cycles. Integer residues and the adjoint flag keep even the minimum exponent safe. FGate retains its positive sign and negates it for the adjoint. IdentityGate validates its target. DiagonalGate and MatrixGate alone join the built-in friends with writable access. They share immutable coefficients across adjoints. Qubit factories use these two classes, so they cannot silently act on larger qudits. Local traversal and spectator order are unchanged.

All built-ins implement Gate::adjoint() with independent unique ownership. External subclasses must now implement this pure virtual method. Rebuild consumers. Ordinary Phase 2 construction and application calls remain valid.

## Validation

MSVC x64 Debug and Release each passed 5,565 assertions (1,012 retained plus 4,553 in local_gates), 15/15 CTest entries (four suites and eleven examples) and a separate installed-package consumer (1/1). The six added examples are powers, inverse_fourier, phases, matrix, rotations and mixed_gates. The consumer uses installed headers and exercises the new symbols. The [CI workflow](../.github/workflows/ci.yml) gates integration on Windows, Linux, macOS and Linux sanitizers. Consult [run history](https://github.com/Balalanca/Qudiv/actions) for commit-specific results.

Use the [README instructions](../README.md) for both builds, installation and the separate consumer. For detailed counts run `ctest --preset debug -V` and `ctest --preset release -V`. Run `build/release/qudiv_tests local_gates` for Phase 3 only (append .exe on Windows).

The new suite uses a fixed seed, independently enumerated tensor rows, dimensions 2 through 7, each target position, complex Householder matrices with column phases, both inverse orders and explicit signs. Rejection tests compare the state exactly. No known failing cases in this scope. The tests do not establish precision at arbitrary dimension or depth. Dense validation is cubic in local dimension. The direct Fourier transform and matrix products use double-precision sums. No implicit renormalization is performed.

## Next authorization boundary

Phase 4 begins with generalized Controlled-SUM. First specify ordered control and target roles, the allowed dimensions, addition and inverse subtraction on basis digits, and nonadjacent spectator tests. Decide the mixed-dimension policy before coding. No controlled operation, circuit, measurement or protocol is included here.

---

# Historical Phase 2 handoff

Phase 2 is merged into `main` under the [MIT License](../LICENSE). No release has been tagged for this milestone. Start a continuation by checking `git status -sb`, the latest commit, [conventions](CONVENTIONS.md) and [roadmap](ROADMAP.md).

## Audit and baseline

The starting point was clean main at `e65e6845dbdcbf94663e7a380e539ff90ae47c58`. The v145 Visual Studio application combined tests and engine, including a test header as a compilation unit. MSVC x64 with /std:c++20 /EHsc /W4 produced 100 passes and no failures. The final counter omitted 64 gate checks because of local counters. MSVC did not emit the reported GCC reorder warning. The declaration and initializer orders did differ. The corrected code passes GCC warnings as errors.

Vectors already owned their data through RAII. Register validation ran twice, strides were recomputed in three places, FGate lacked an include guard, and a writable amplitude reference bypassed normalization checks. The unprotected single target could not express an ordered pair. Replicating that indexing for future controls risked swapped tensor factors or partial mutation before a later invalid target was discovered.

## Architecture and migration

- Replace flat includes with `<qudiv/core/QuantumRegister.hpp>`, `<qudiv/core/StateVector.hpp>` and `<qudiv/gates/XGate.hpp>` etc. Link `Qudiv::qudiv`. The old test application was replaced after a successful MSVC CMake build. See [build instructions](../README.md).
- Register and single-argument state constructors are explicit. Use direct initialization to make shape construction and potentially large state allocations visible. A register owns dimensions, checked suffix strides and the total. Computing metadata takes linear work in subsystem count. No state is allocated. Coordinates use caller-owned spans. Bad lengths and dimensions throw invalid_argument, out-of-range digits, indices or targets throw out_of_range, and product overflow throws overflow_error.
- A state owns a register copy and contiguous amplitudes. An impossible vector length throws length_error. Actual memory exhaustion can still throw bad_alloc or trigger host memory limits. Budget roughly 16 bytes per amplitude on typical systems, plus input copies and scratch space.
- Reading amplitude(i) now returns a checked const reference. Replace direct writes with a complete validated assign_amplitudes(span). The no-argument overload still resets to the zero ket. The vector constructor now copies from a const reference to keep input aliases outside state storage. Replacement checks length, component finiteness and squared norm before swapping a private copy. Invalid input throws invalid_argument and preserves the old state. Budget temporary space for the copy.
- amplitudes() and targets() return borrowed read-only spans. Keep the owner alive. Reacquire views after replacement, assignment or move. Only reassign or destroy moved-from objects. Copying a state duplicates amplitudes. A kernel updates existing storage in place. Do not write to the same state concurrently.
- Gate owns an ordered list of unique targets. Empty or duplicate lists throw invalid_argument. Existing XGate(i), ZGate(i), FGate(i) and apply(state) calls remain valid. The concrete classes are final. For derived operations replace the old protected index and virtual apply with Gate({i,...}), targets() and an apply_kernel override. The base checks every index before dispatch. Future dimension-specific restrictions belong before any kernel writes. The gate borrows a state for a call and keeps no state pointer.
- Only built-in friends get a writable span. New trusted kernels need explicit review. Mathematical actions live in individual gate source files. The private local.hpp traversal supplies start, step and dimension for each fixed spectator tuple. X cycles a slice in place, Z multiplies by unit phases and F buffers one output slice before overwriting. For total size D and local dimension d, X and Z take O(D) time and F takes O(Dd) with O(d) scratch. No full unitary is stored.

## Acceptance evidence

The local Windows x64 environment used MSVC 19.51.36260, CMake 4.3.1-msvc1 and Ninja 1.13.2. Debug and Release each passed 8/8 CTest entries plus 1/1 in a separate consumer configured against an installed package. The three numerical suites reported 1,012 passing checks with zero failures per build. All five public examples ran. The [nine CI jobs at 6671a55](https://github.com/Balalanca/Qudiv/actions/runs/50697054786) passed on Windows MSVC, Linux GCC and Clang, and macOS Clang in both configurations, plus a Linux Clang ASan/UBSan job.

| CTest group | Source | Assertions | Coverage |
|---|---|---:|---|
| legacy | test_register.cpp | 12 | Shapes, dimensions, invalid inputs, overflow |
| legacy | test_stateVector.cpp | 24 | Default, complex, Bell and mixed input states, bad counts, norms, NaN, infinity, overflow, bounds |
| legacy | test_gates.cpp | 64 | X shifts, Z phases, Fourier signs, spectator groups, superpositions, invalid targets, identities and norms |
| architecture | architecture.cpp | 615 | Six exhaustive odometers, boundaries, nonadjacent dispatch probe, read-only API, replacement and tolerance |
| reference | reference.cpp | 297 | Independent tensor rows on a complex 24-entry state and the Weyl relation |

The original check expressions remain in their corresponding test files. The lightweight in-tree Suite uses one local context per process and reports file and line even in Release. This preserves the existing tests without introducing a package dependency. Run `ctest --preset release -V` for per-group counts or run the qudiv_tests executable directly for the combined count.

Failure control performed in an isolated source copy only. In test_gates.cpp the first expected X index was changed from 12 to 13. Rebuilding Release and running qudiv_tests legacy gave 99 passes, 1 failure, process code 1. CTest restricted to legacy returned 8. Keep that deliberate error out of normal sources.

## Review boundary

All twelve Phase 2 engineering steps are implemented. There are no performance claims, deep-circuit error guarantees, controls, measurements, circuits, protocols or language bindings. See the [precision policy](CONVENTIONS.md).

Next is Phase 3, generalized quantum gate system, only on explicit approval. Begin with a written specification of local powers, inverses, parameter domains and dimension validation. Preserve the positive Fourier sign and use independent reference matrices. Leave controlled operations for Phase 4.
