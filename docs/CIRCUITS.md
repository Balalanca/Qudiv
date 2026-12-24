# Quantum circuits

A `QuantumCircuit` describes a register and an ordered sequence of operations. Reuse it for several inputs. It holds no amplitudes. The separate `StateVectorSimulator` applies existing kernels sequentially and returns a new state.

## Prepare and unprepare a qutrit pair

```cpp
#include <qudiv/circuit/QuantumCircuit.hpp>
#include <qudiv/gates/MultiQudit.hpp>
#include <cmath>

int main() {
    qudiv::QuantumCircuit prepare({3,3});
    prepare.f(0).csum(0,1);
    auto pair = prepare.run();
    auto restored = prepare.inverse().run(pair);

    qudiv::QuantumCircuit phase({3,3});
    phase.add(qudiv::ControlledPhaseGate(0,1));
    auto combined = prepare.compose(phase);
    auto output = combined.run();
    return std::abs(restored.amplitude(0)-1.0) < 1e-12 &&
           std::abs(output.norm_squared()-1.0) < 1e-12 ? 0 : 1;
}
```

The first Fourier gate produces equal amplitudes on slots 0, 3 and 6. CSUM moves them to 0, 4 and 8. The inverse first subtracts the control digit and then applies the negative Fourier transform. See the [executable example](../examples/circuit.cpp).

## Construction and inspection

- Supply a dimension vector or a QuantumRegister. The circuit stores a register copy. `getRegister()` borrows that copy.
- `x(t,power)`, `z(t,power)`, `f(t)` and `csum(control,target)` append operations. Powers default to one. Use `add(gate)` for every [gate family](GATES.md), including factories such as `qubit::ry(0,0.2)` and owned adjoints.
- `insert(index,gate)` inserts before a zero-based position. Inserting at `size()` appends. Both insertion methods return the same circuit by reference for chaining.
- `size()` counts operations including identity gates. `operation(index)` returns a borrowed const Gate reference. Its `targets()` preserve role order, including controls. Keep the owner alive while inspecting. Invalid indices throw std::out_of_range.
- A concrete lvalue is copied, a temporary can be moved and a std::unique_ptr<Gate> transfers ownership. A null pointer throws std::invalid_argument. Copies of circuits have independent lists sharing immutable gate objects. Moving transfers ownership. Only reassign or destroy a moved-from circuit. Custom gates must be safe to share through const access.
- `validate()` checks every operation against register metadata without allocating a statevector. Insertion checks compatibility before changing the list. Gate::validate checks indices then delegates shape constraints to validate_dimensions. Custom gates should override that hook if they require particular radices.

## Execution and algebra

`run()` starts at the all-zero basis ket. `run(initial)` copies a compatible state, leaving the input unchanged even if execution throws. The explicit equivalent is `qudiv::StateVectorSimulator{}.run(circuit,initial)` from `<qudiv/circuit/StateVectorSimulator.hpp>`. An empty circuit acts as the identity. Execution uses one working state and the individual gates' scratch space. Supplying an initial state keeps the original in memory as well.

`a.compose(b)` returns a new circuit executing a then b. Composition and supplied inputs require identical ordered subsystem dimensions. Equal total length alone is insufficient. Mismatches throw std::invalid_argument.

`inverse()` reverses the sequence and obtains each adjoint. It throws std::logic_error before requesting any adjoint when `is_unitary()` is false. All current built-ins are unitary. A future irreversible operation must declare this through the classification hook. Use [ShotCircuit](MEASUREMENT.md) for measurements and classical feedback between unitary blocks.

## Logical depth

For each operation assign one plus the maximum previous layer across its participating subsystems, initially zero. Assign that layer to all its operands. The greatest assigned layer is the depth. Disjoint operations can share a layer, even across a composition boundary. Controls count as operands and each operation costs one layer. For example X on 0, X on 0, Z on 1, CSUM on (0,1) have layers 1, 2, 1, 3. Empty depth is zero.

Computing depth takes linear time in register width plus total operand count and linear auxiliary space in width. This is a dependency metric. It makes no prediction about hardware timing, physical connectivity or runtime parallelism.
