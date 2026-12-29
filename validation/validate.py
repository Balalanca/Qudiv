"""Independent references. Run with the directory containing both native executables."""
import itertools
import math
import os
from pathlib import Path
import subprocess
import sys
import tempfile
from collections import defaultdict

import numpy as np
from qiskit import QuantumCircuit
from qiskit.quantum_info import Statevector

HERE = Path(__file__).resolve().parent
ERRORS = defaultdict(list)


def compare(name, actual, expected):
    a, b = np.asarray(actual), np.asarray(expected)
    if a.shape != b.shape:
        raise ValueError(f"{name}: {a.shape} vs {b.shape}")
    error = np.max(np.abs(a-b))
    if not error < 1e-12:
        raise ValueError(f"{name} error {error}")
    ERRORS[name].append(error)


def numpy_circuit(initial, t):
    # Apply the local prefix via tensor algebra and the rest via basis enumeration.
    a, _, c = initial.shape
    d = initial.shape[t]
    j = np.arange(d)
    phases = np.exp(2j*np.pi*13*j/d)
    fourier = np.exp(2j*np.pi*np.outer(j,j)/d)/np.sqrt(d)
    local = np.diag(np.exp(0.17j*(j+1))) @ fourier @ np.diag(phases)
    x = np.moveaxis(np.roll(initial, -7, axis=t), t, 0)
    x = np.moveaxis(np.tensordot(local, x, axes=1), 0, t)
    out = np.zeros_like(initial)
    for (i, k, l), value in np.ndenumerate(x):
        i = (i+l) % a
        value *= np.exp(2j*np.pi*i*l/c)
        if a == c:
            i, l = l, i
        if k == 1:
            joint = l*a+i
            value *= np.exp(0.31j*joint)
            l, i = divmod((joint+1) % (a*c), a)
        out[i, k, l] = value
    return out


def qiskit_circuit(initial, t):
    q = QuantumCircuit(3)
    wire = 2-t
    q.y(wire)
    q.h(wire)
    q.s(wire)
    q.t(wire)
    q.p(-0.23, wire)
    q.rx(0.47, wire)
    q.ry(-0.81, wire)
    q.rz(1.37, wire)
    q.cx(2, 0)
    q.cz(0, 1)
    q.swap(1, 2)
    q.ch(2, 0)
    return Statevector(initial.ravel()).evolve(q).data


def validate(output):
    lines = iter(output.splitlines())

    def numbers():
        return np.array([float(x) for x in next(lines).split()])

    def vector():
        return numbers().view(np.complex128)

    shapes = [(2,2,2), (3,3,3), (2,3,4), (5,2,3)]
    for shape, t, _ in itertools.product(shapes, range(3), range(8)):
        if tuple(numbers()) != (*shape, t):
            raise ValueError("Unexpected trial order")
        initial = vector().reshape(shape)
        expected = numpy_circuit(initial, t)
        compare("circuit", vector(), expected.ravel())
        compare("inverse", vector(), initial.ravel())
        marginal = (abs(expected)**2).sum(axis=1).T
        compare("probability", numbers(), marginal.ravel())
        compare("branch", numbers(), [marginal[1,0]])
        post = np.zeros_like(expected)
        post[0,:,1] = expected[0,:,1]/np.sqrt(marginal[1,0])
        compare("collapse", vector(), post.ravel())
        m = expected.transpose(2,0,1).reshape(-1, shape[1])
        compare("density", vector(), (m @ m.conj().T).ravel())
        s = np.linalg.svd(m, compute_uv=False)
        compare("Schmidt", numbers(), s)
        p = s[s > 0]**2
        entropy = -p @ np.log2(p)
        compare("entropy", numbers(), [entropy, entropy])
        if shape == (2,2,2):
            compare("Qiskit", vector(), qiskit_circuit(initial, t))
    for name, errors in ERRORS.items():
        print(f"{name:12} {len(errors):3} max {max(errors):.6g}")
    print("dimension steps peak_norm_squared_error final_amplitude_error")
    for d, steps in itertools.product((2,3,5,7), (100,1000,10000)):
        row = numbers()
        if tuple(row[:2]) != (d, steps) or not np.all((row[2:] >= 0) & (row[2:] <= 1e-10)):
            raise ValueError(row)
        print(d, steps, *(f"{v:.6g}" for v in row[2:]))
    counts = numbers()
    z = abs(counts-20000)/math.sqrt(60000*2/9)
    if counts.shape != (3,) or counts.sum() != 60000 or not max(z) < 7:
        raise ValueError(counts)
    print("counts", counts, "max sigma", max(z))
    for d in range(2, 7):
        source = vector()
        a, b = map(int, next(lines).split())
        if not (0 <= a < d and 0 <= b < d):
            raise ValueError("Invalid classical result")
        # Project onto the observed Bell outcome, then apply Bob's corrections.
        j = np.arange(d)
        branch = np.roll(source*np.exp(-2j*np.pi*a*j/d), b)/d
        compare("teleport mass", np.vdot(branch, branch), 1/d**2)
        corrected = np.roll(branch, -b)*np.exp(2j*np.pi*a*j/d)/np.linalg.norm(branch)
        compare("teleport", vector(), corrected)
    for name in ("teleport mass", "teleport"):
        print(name, "max", max(ERRORS[name]))
    if next(lines, None) is not None:
        raise ValueError("Unexpected trailing records")


def main(directory):
    def run(name):
        binary = directory / (name + (".exe" if os.name == "nt" else ""))
        return subprocess.check_output([binary], text=True)

    validate(run("validation_probe"))
    with tempfile.TemporaryDirectory() as tmp:
        actual = Path(tmp)/"actual.csv"
        actual.write_text(run("dense_coding"), encoding="utf-8")
        subprocess.run([sys.executable, HERE.parent/"examples"/"compare_messages.py",
                        HERE/"messages.csv", actual], check=True)


if __name__ == "__main__":
    main(Path(sys.argv[1]).resolve())
