# Scientific validation · 29 December 2026

The largest short-circuit amplitude error against NumPy was 2.49 × 10⁻¹⁵. Repeated Fourier gates exposed a different limit. After 10,000 gates on a qutrit the squared norm had drifted by up to 2.97 × 10⁻¹², enough for a subsequent measurement to reject the state.

## Reproduce

From the repository root, use the [build prerequisites](../README.md) and Python 3.13. The reference packages are for testing only. Activate the virtual environment before installing them.

```sh
cmake --preset release -DCMAKE_COMPILE_WARNING_AS_ERROR=ON
cmake --build --preset release
ctest --preset release
python -m venv build/validation-env
# PowerShell
./build/validation-env/Scripts/Activate.ps1
# On POSIX use . build/validation-env/bin/activate instead
python -m pip install --only-binary=:all: -r validation/requirements.txt
python validation/validate.py build/release
```

Repeat with debug in place of release. For multi-configuration generators pass the directory containing both validation_probe and dense_coding. A nonzero exit indicates failure. CI runs the native probe in every configuration, including Clang address and undefined-behavior sanitizers. Linux GCC Release also runs the external comparisons. Sanitizers check exercised paths only.

## Design

[Native probe](../validation/probe.cpp) uses mt19937_64 seeded with 20261229. Real and imaginary components are independent uniform draws on a 53-bit grid in [−1,1), normalized once. The probe transmits doubles with 17 significant decimal digits to the [reference driver](../validation/validate.py). This preserves binary64 values across the text boundary. The inputs are reproducible stress cases without a Haar-distribution assumption.

Eight inputs at each of three target positions on (2,2,2), (3,3,3), (2,3,4) and (5,2,3) yield 96 trials. The 24 qubit trials also exercise a separate Qiskit circuit. Counts below describe related diagnostics on these same states. The native regression suite retains its 16,873 assertions.

- NumPy applies signed shifts, positive clock phases, positive Fourier and configurable diagonals by array operations. Independent basis enumeration handles mixed addition, controlled phase, equal-radix swap and an ordered (2,0) phased permutation controlled by digit 1 of wire 1. The native sequence includes identity. Applying its adjoint must recover each input. A wire at the register length must be rejected with every amplitude unchanged.
- The qubit circuit uses Y, H, S, T, phase, Rx, Ry, Rz, CX, CZ, SWAP and controlled H. Qudiv wire t maps to Qiskit wire 2−t. This gives identical flattened basis indices without reversing the statevector. Rotations use radians and the negative half-angle convention. Compare complex amplitudes directly. Physical equivalence via optimized global phase is separately tested in the [analysis suite](../tests/analysis.cpp).
- For retained wires (2,0), transpose the array to (2,0,1) and reshape as M. Compare the marginal, the normalized (1,0) branch, MM†, singular values and base-two entropy from their squares. Entropy is checked against both native routes.
- [Local](../tests/local_gates.cpp) and [joint](../tests/multi_qudit.cpp) gate tests complement these integrated circuits with individual operator checks. [Architecture](../tests/architecture.cpp) covers dimension overflow, shape errors and index boundaries. [Measurement](../tests/measurement.cpp) checks impossible projections, duplicate wires and atomic rejection. [Circuit](../tests/circuits.cpp) tests cover construction and invalid inversion.

## Measured absolute errors

Windows x64 MSVC Release, Python 3.13, NumPy 2.6.0 and Qiskit 2.6.3. Maxima across entries and trials, with no phase adjustment.

| Quantity | Maximum |
|---|---:|
| NumPy circuit amplitude | 2.49e-15 |
| Inverse recovery | 3.65e-16 |
| Qiskit circuit amplitude | 2.48e-16 |
| Marginal probability | 8.88e-16 |
| Selected branch probability | 5.13e-16 |
| Conditional amplitude | 7.45e-15 |
| Reduced density entry | 8.88e-16 |
| Schmidt coefficient | 8.88e-16 |
| Entropy in bits | 1.47e-14 |
| Teleported amplitude | 7.24e-16 |

The absolute 1e-12 threshold accommodates accumulated binary64 roundoff and conditioning of projection and small eigenvalues. All listed comparisons also pass at 1e-13. A 1e-14 threshold would reject the largest entropy difference. This tolerance study applies only to the sampled circuits.

## Protocols and sampling

The [214-row manifest](../validation/messages.csv) preserves the ideal [thesis reconstruction data](https://github.com/Balalanca/Generalized-Superdense-Coding/blob/6a49dfaff7eb9c26dc42bf8f05c410f4dadede9d/results/simulated/messages.csv) from Victor Militaru, Git blob d62c52e8e76b9e255d798957bca71569cbea23ec. Verify with `git rev-parse HEAD:validation/messages.csv`. The driver compares each raw wire outcome, decoded message, success flag and probability in order. All 4 standard, 90 qudit and 120 GHZ labels matched. Maximum probability difference was 4.44e-16. See [protocol conventions](PROTOCOLS.md) for overlap checks. Historical hardware measurements are excluded.

For one fresh input per dimension 2–6, NumPy reconstructs the observed teleportation branch analytically and compares its corrected ket against Bob's output. The [native protocol suite](../tests/protocols.cpp) exercises every correction branch.

A separate 60,000-shot qutrit Bell marginal produced counts 19,965, 20,036 and 19,999. The largest deviation was 0.312 binomial standard deviations, below the seven-sigma regression limit. Counts are correlated. This single seeded sample cannot establish randomness quality.

## Accumulation without renormalization

Each run repeatedly applies F to one normalized complex state. Since F⁴ = I, the exact output at each checkpoint equals the input. Entries below are peak absolute squared-norm errors through each checkpoint. The final column compares amplitudes at step 10,000.

| d | 100 | 1,000 | 10,000 | Final amplitude error |
|---|---:|---:|---:|---:|
| 2 | 9.99e-15 | 9.99e-15 | 1.33e-14 | 6.90e-13 |
| 3 | 2.78e-14 | 3.01e-13 | 2.97e-12 | 3.35e-12 |
| 5 | 1.08e-14 | 1.19e-13 | 1.21e-12 | 6.42e-13 |
| 7 | 2.19e-14 | 2.18e-13 | 2.21e-12 | 1.90e-12 |

The 1e-10 stress-test ceiling allows several dozen binary64 rounding units per transform over 10,000 steps. It is an empirical regression guard. State validation retains its 1e-12 squared-norm limit. Monitor norm_squared() before measurement or analysis. No automatic correction is performed. Errors depend on dimension, sequence and platform.
