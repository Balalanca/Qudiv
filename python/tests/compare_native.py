"""Replay the native validation probe through the installed Python wheel."""
import subprocess
import sys
import numpy as np
import qudiv as q

lines = iter(subprocess.check_output([sys.argv[1]], text=True).splitlines())


def numbers():
    return np.fromstring(next(lines), sep=" ")


def same(a, b):
    np.testing.assert_allclose(a, b, atol=1e-12, rtol=0)


for _ in range(96):
    a, b, c, t = map(int, next(lines).split())
    dims = [a, b, c]
    initial = q.StateVector(q.QuantumRegister(dims), numbers().view(complex))
    circuit = q.QuantumCircuit(dims).add(q.IdentityGate(t)).x(t, -7).z(t, 13).f(t)
    circuit.add(q.DiagonalGate(t, 0.17*(1+np.arange(dims[t]))))
    circuit.add(q.CSUMGate.mixed(2, 0)).add(q.ControlledPhaseGate(0, 2))
    if a == c:
        circuit.add(q.SwapGate(0, 2))
    matrix = np.roll(np.diag(np.exp(0.31j*np.arange(a*c))), 1, axis=0)
    circuit.add(q.MatrixGate([2, 0], matrix).controlled_by(1, 1))
    state = circuit.run(initial)
    same(state.amplitudes, numbers().view(complex))
    same(circuit.inverse().run(state).amplitudes, numbers().view(complex))
    same(state.probabilities([2, 0]), numbers())
    projected = q.StateVector(state.register, state.amplitudes)
    same(q.collapse(projected, [2, 0], [1, 0]), numbers()[0])
    same(projected.amplitudes, numbers().view(complex))
    rho = q.reduced_density(state, [2, 0])
    same(rho.numpy().ravel(), numbers().view(complex))
    same(q.schmidt(state, [2, 0]).coefficients, numbers())
    same([q.von_neumann_entropy(rho), q.entanglement_entropy(state, [2, 0])], numbers())
    if dims == [2, 2, 2]:
        gates = [q.y(t), q.h(t), q.s(t), q.t(t), q.phase(t, -0.23),
                 q.rx(t, 0.47), q.ry(t, -0.81), q.rz(t, 1.37), q.CSUMGate(0, 2),
                 q.ControlledPhaseGate(2, 1), q.SwapGate(1, 0), q.h(2).controlled_by(0, 1)]
        other = q.QuantumCircuit(dims)
        for gate in gates:
            other.add(gate)
        same(other.run(initial).amplitudes, numbers().view(complex))
print("96 native trials matched the Python wheel")
