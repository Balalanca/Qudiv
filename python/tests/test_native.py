from concurrent.futures import ThreadPoolExecutor
import gc
import numpy as np
import pytest
import qudiv as q


def test_register():
    reg = q.QuantumRegister([2, 3, 4])
    assert len(reg) == 3 and reg.total_dimension == 24
    assert reg.coordinates(19) == [1, 1, 3]
    assert reg.flat_index([1, 1, 3]) == 19
    assert reg.stride(1) == 4 and reg.dimension(1) == 3
    with pytest.raises(IndexError):
        reg.coordinates(24)


def test_ownership():
    src = np.array([1, 0, 0, 0], dtype=np.float32)[::2]
    state = q.StateVector(q.QuantumRegister([2]), src)
    src[:] = 0
    data = state.amplitudes
    assert data.flags.owndata and data.flags.c_contiguous and data.dtype == np.complex128
    data[:] = 0
    np.testing.assert_array_equal(state.amplitudes, [1, 0])
    state.assign([0, 1j])
    saved = state.amplitudes
    del state
    gc.collect()
    np.testing.assert_array_equal(saved, [0, 1j])


@pytest.mark.parametrize("bad", [[0, 0], [1], [1, np.nan], [[1, 0]], [1, 1]])
def test_atomic_assignment(bad):
    state = q.StateVector(q.QuantumRegister([2]))
    with pytest.raises(ValueError):
        state.assign(bad)
    np.testing.assert_array_equal(state.amplitudes, [1, 0])


def test_matrix_order_and_lifetime():
    mat = np.asfortranarray(np.roll(np.eye(6), 1, axis=0))
    gate = q.MatrixGate([2, 0], mat).controlled_by(1, 1)
    circuit = q.QuantumCircuit([2, 2, 3]).x(1).add(gate)
    mat[:] = 0
    del gate
    gc.collect()
    output = circuit.run()
    assert output.amplitudes[9] == 1
    assert circuit.inverse().run(output).amplitudes[0] == 1
    for bad in (np.ones((2, 3)), np.zeros((2, 2)), np.eye(2).ravel()):
        with pytest.raises(ValueError):
            q.MatrixGate([0], bad)


def test_gates():
    gates = [q.IdentityGate(1), q.XGate(0, -3), q.ZGate(1), q.FGate(1),
             q.DiagonalGate(0, [0, 0.7]), q.CSUMGate(0, 1), q.ControlledPhaseGate(1, 0),
             q.SwapGate(0, 1), q.y(0), q.h(0), q.s(1), q.t(1), q.phase(0, 0.1),
             q.rx(0, 0.5), q.ry(1, 0.2), q.rz(1, -0.5)]
    state = q.bell()
    for gate in gates:
        assert gate.targets
        gate.apply(state)
        q.QuantumCircuit([2, 2]).add(gate.adjoint())
        gate.adjoint().apply(state)
        np.testing.assert_allclose(state.amplitudes, q.bell().amplitudes, atol=1e-12)
    with pytest.raises(ValueError):
        q.QuantumCircuit([3]).add(q.h(0))
    with pytest.raises(IndexError):
        q.QuantumCircuit([2]).f(1)


def test_mixed_and_composition():
    c = q.QuantumCircuit([3, 2]).x(0, 2).add(q.CSUMGate.mixed(0, 1))
    assert len(c) == c.depth() == 2
    assert c.run().amplitudes[4] == 1
    assert c.compose(c.inverse()).run().amplitudes[0] == 1


def test_measurement():
    state = q.bell(3)
    snapshot = q.Distribution(state, [0])
    np.testing.assert_allclose(state.probabilities([1]), np.ones(3)/3)
    assert q.collapse(state, [1], [2]) == pytest.approx(1/3)
    assert q.measure(state, q.Engine(7)) == [2, 2]
    assert snapshot.histogram(q.Engine(9), 100) == snapshot.histogram(q.Engine(9), 100)
    assert set(snapshot.histogram(q.Engine(1), 200)) == {(0,), (1,), (2,)}
    with pytest.raises(ValueError):
        q.collapse(state, [0], [1])


def test_feedback():
    reg = q.QuantumRegister([2, 2])
    initial = q.StateVector(reg)
    program = q.ShotCircuit(reg).append(q.QuantumCircuit(reg).f(0).csum(0, 1))
    program.measure([0]).if_equal(0, [1], q.QuantumCircuit(reg).x(1)).measure([1])
    assert program.run_shots(initial, q.Engine(2), 128) == {(0,): 128}
    shot = program.run(initial, q.Engine(3))
    assert shot.records[-1] == [0] and shot.state.norm_squared() == pytest.approx(1)


def test_analysis():
    state = q.ghz(3, 3)
    rho = q.partial_trace(state, [1, 2])
    np.testing.assert_allclose(rho.numpy(), np.eye(3)/3)
    np.testing.assert_allclose(rho.eigenvalues(), np.ones(3)/3)
    assert q.von_neumann_entropy(rho) == pytest.approx(np.log2(3))
    assert q.entanglement_entropy(state) == pytest.approx(np.log2(3))
    assert q.schmidt(state).rank() == 3
    assert q.equivalent(state, q.StateVector(state.register, 1j*state.amplitudes))


@pytest.mark.parametrize("d", range(2, 7))
def test_protocols(d):
    source = q.QuantumCircuit([d]).f(0).z(0).run()
    assert q.fidelity(source, q.teleport(source, q.Engine(7)).receiver) == pytest.approx(1)
    for m in range(d):
        for n in range(d):
            assert q.decode_pair(q.encode_pair(d, m, n)).probabilities()[m*d+n] == pytest.approx(1)
    assert q.recover_bits(q.measure(q.decode_bits(q.encode_bits([1, 0, 1])), q.Engine(1))) == [1, 0, 1]


def test_parallel_snapshots():
    c = q.QuantumCircuit([3, 3]).f(0).csum(0, 1)
    with ThreadPoolExecutor(4) as pool:
        for state in pool.map(lambda _: c.run(), range(16)):
            np.testing.assert_allclose(state.amplitudes, np.eye(3).ravel()/np.sqrt(3), atol=1e-12)
