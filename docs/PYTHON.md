# Python and NumPy

## Build from a checkout

Use CPython 3.10+ with development headers, a C++20 compiler and network access for build dependencies and the pinned Eigen archive. In a fresh virtual environment at the repository root run

```sh
python -m pip install ".[test]"
python -m pytest -q python/tests
python python/tests/run_notebooks.py
```

For simulation alone use `python -m pip install .`. For a source archive and a platform-specific wheel built from that archive, install `build` and run `python -m build`. Install the resulting wheel by path in a compatible environment. The development version 0.1.0.dev0 is a placeholder. No package has been published. The C++ build leaves QUDIV_BUILD_PYTHON off by default. The Python build turns it on through scikit-build-core and links pybind11 bindings to the same static library.

## Prepare and sample an entangled pair

```python
import numpy as np
import qudiv as q

pair = q.QuantumCircuit([3, 3]).f(0).csum(0, 1)
state = pair.run()
np.testing.assert_allclose(state.probabilities().reshape(3, 3), np.eye(3)/3, atol=1e-12)
rng = q.Engine(42)
print(q.Distribution(state).histogram(rng, 1000))
print(q.measure(state, rng, [0]))
```

Fourier uses the positive exponent. CSUM copies the first digit into the initially zero second digit, so only 00, 11 and 22 occur. Distribution snapshots probabilities and samples without collapse. Measurement changes the state. Pass an explicit engine to control the random stream. ShotCircuit supports mid-circuit measurement and classical conditions.

## Exchange data

```python
reg = q.QuantumRegister([2, 3])
v = np.zeros(6, dtype=np.complex128)
v[reg.flat_index([1, 0])] = 1
psi = q.StateVector(reg, v)
shift = np.roll(np.eye(3), 1, axis=0)
circuit = q.QuantumCircuit(reg).add(q.MatrixGate([1], shift))
result = circuit.run(psi)
assert np.argmax(result.probabilities()) == reg.flat_index([1, 1])
print(q.reduced_density(result, [1]).numpy())
```

- Supply a flat normalized vector of length equal to the register dimension. For a matrix supply a square array whose side equals the product of target dimensions. Target order matters. The last digit varies fastest. Inputs convert to C-contiguous complex128 and copy into native storage, including strided arrays.
- The amplitudes property has no setter. It returns a writable, independently owned complex128 vector. DensityMatrix.numpy() returns a writable complex128 matrix and probabilities() a writable float64 vector. All are C-order copies. There are no borrowed array views. Use psi.assign(v) for validated replacement.
- Circuit builders return the circuit and store gates by value. Gate.apply mutates its argument. QuantumCircuit.run returns a new state. Circuit execution, schmidt and entanglement_entropy release the GIL after copying inputs. Budget memory for these snapshots. Avoid concurrent mutation of shared objects.
- Invalid shapes, normalization or nonunitary matrices raise ValueError. Out-of-range indices can raise IndexError and incompatible Python arguments TypeError. Native precision and [drift limits](CONVENTIONS.md) apply.

Use add with XGate, ZGate, FGate, IdentityGate, DiagonalGate, MatrixGate, CSUMGate, ControlledPhaseGate, SwapGate or the qubit helpers y, h, s, t, phase, rx, ry and rz. Use inverse() for a unitary circuit or adjoint() on a gate. For state analysis try fidelity, partial_trace or schmidt. For protocols see encode_pair, decode_pair and teleport in the [Python tests](../python/tests/test_native.py).

## Reproduce the checks

After a native test build, run `python python/tests/compare_native.py build/validation_probe` with the actual executable path. The probe checks binding parity across 96 trials. The separate [validation suite](VALIDATION.md) supplies independent mathematical references.

Open [mixed registers and measurement](../notebooks/01_mixed_registers.ipynb) and [coding and timing](../notebooks/02_coding_and_timing.ipynb) in Jupyter with the installed environment. Each runs in a fresh kernel. For Colab upload either notebook and enable its source installation line, pinning the desired Git commit. Colab execution remains unverified.
