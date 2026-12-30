# Statevector performance · 30 December 2026

On this laptop, 32-gate circuits took 3.56× to 4.87× less time by the ratio of baseline to optimized medians. These circuits intentionally exercise the changed gates. Other mixes and machines can give different results.

| Register | Amplitudes | State KiB | 32 gates before (µs) | After (µs) | Speedup |
|---|---:|---:|---:|---:|---:|
| 8 qubits | 256 | 4 | 179.07 | 50.27 | 3.56× |
| 15 qubits | 32768 | 512 | 22514.50 | 5023.05 | 4.48× |
| 8 qutrits | 6561 | 102.52 | 7083.58 | 1453.72 | 4.87× |
| 5 × ten qubits × 3 | 15360 | 240 | 23273.30 | 5017.52 | 4.64× |

![Circuit and controlled phase ratios](../benchmarks/circuits.svg)

## Profile and decisions

The first timing pass on the unchanged Phase 9 kernels identified repeated trigonometric evaluation as a candidate. For the mixed register the first-wire Fourier operation took about 3.20 ms, Z took 741 µs and a precomputed diagonal took 72 µs. Inspection showed a polar conversion for every Fourier term and every nonzero clock digit in every slice.

- A per-call table uses conjugate symmetry and the exact even midpoint. The direct Fourier loop advances exponents modulo d without multiplying large indices. It reuses one output buffer across slices. Work remains O(Dd) for D amplitudes. Both Fourier directions on qubits use in-place sums and differences with no kernel allocation.
- Z groups contiguous runs sharing a digit. Qubit Z negates the second half of each block. Controlled phase looks up its exponent modulo the target radix. Both remain O(D).
- A table costs 16d bytes here. For non-qubit Fourier the output and roots together use 32d bytes. General Z and controlled phase trade constant scratch for linear scratch. One state uses 16D bytes, excluding metadata, copies and allocator overhead. These are payload sizes derived from sizeof, not process peak memory.
- No global cache, explicit SIMD, fast math or additional threads. The timings support removing repeated phase evaluation. They do not establish an advantage for concurrency or explicit vector instructions.

![Gate ratios by target](../benchmarks/gates.svg)

## Measurements and limits

[Before](../benchmarks/before.csv) and [after](../benchmarks/after.csv) contain all 64 workloads each. Intel Core i5-1235U, Windows 11 Pro 10.0.26300, MSVC 19.51.36260.0 x64 Release /O2, complex double, one application thread. Both builds use compiler optimization. The reference uses the original algorithms at 84200c6.

The [driver](../benchmarks/kernels.cpp) warms up once and measures seven batches with steady_clock per workload. [report.py](../benchmarks/report.py) runs three pairs in AB, BA, AB order. Each CSV reports the median of three process medians and the minimum and maximum across all batches, in microseconds per operation. Batch counts are in the files. Divide D by median_us for millions of amplitudes per second for a full pass. Mixed first-wire F rose from 5.78 to 52.83 million amplitudes/s.

Gates run in place on deterministic equal-magnitude complex data reset outside each batch. First and last wires exercise strided and contiguous slices. Circuits include the input copy, repeating F on the first wire, Z on the last, X on the first and mixed CSUM from first to last. Initialization creates a zero-basis state. Marginal construction retains the last wire. Sampling draws a full label from a fixed distribution with seed 42. Reduction retains the first wire. Checksums consume results.

The laptop was unpinned. Unchanged operations varied from 0.62× to 1.80×. CSUM alone measured slower on all four shapes (0.71×–0.89×). This run cannot separate scheduling, clock changes and binary layout effects. No speedup is inferred for unchanged paths. The tested states fit in 512 KiB each. Large, memory-bound workloads are outside these results.

## Correctness

The [independent suite](VALIDATION.md) passed after optimization, including 214 messages. Maximum circuit amplitude errors were 2.22e-15 against NumPy and 2.48e-16 against Qiskit. Maximum entropy difference was 2.00e-14 bits. Extra tests compare both Fourier directions and negative clock powers with direct matrices at dimensions 16 and 31 on three wire positions.

Peak squared-norm drift over 10,000 Fourier operations for dimensions 2, 3, 5 and 7 was 1.01e-14, 2.90e-13, 1.49e-12 and 2.56e-12 respectively. Drift increased for 5 and 7 relative to Phase 9. Both still exceed the 1e-12 measurement limit at some depths. The 1e-10 stress guard passed without renormalization. Bitwise agreement is not guaranteed.

## Reproduce

Run from the root with Ninja, Python 3.10+ and the [build prerequisites](../README.md). The script replaces the tracked timing tables and plots when given two binaries. Without arguments it redraws the stored results.

```sh
git worktree add --detach build/reference 84200c6
cmake -S build/reference -B build/old -G Ninja -DCMAKE_BUILD_TYPE=Release -DQUDIV_BUILD_TESTS=OFF -DQUDIV_BUILD_EXAMPLES=OFF
cmake --build build/old
cmake --install build/old --prefix build/old-package
cmake -S benchmarks -B build/before -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="$PWD/build/old-package"
cmake --build build/before
cmake --preset release -DQUDIV_BUILD_BENCHMARKS=ON
cmake --build --preset release
ctest --preset release
python benchmarks/report.py build/before/qudiv_bench build/release/qudiv_bench
```

Append .exe on Windows. Run the independent validation commands separately. CI builds the optional benchmark without enforcing machine-specific timing thresholds.
