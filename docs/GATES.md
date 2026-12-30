# Quantum gate reference

Use the headers under `<qudiv/gates/>`. Local gate classes have matching .hpp files. Two-subsystem classes share MultiQudit.hpp. The eight functions in `qudiv::qubit` share `Qubit.hpp`. Names below assume `using namespace qudiv`. Targets are zero-based. Angles are finite doubles in radians. All operators act on column vectors.

## Applying and inverting

```cpp
#include <qudiv/gates/FGate.hpp>
#include <qudiv/gates/XGate.hpp>
#include <qudiv/gates/ZGate.hpp>

int main() {
    qudiv::StateVector state(qudiv::QuantumRegister({2,3,4}));
    qudiv::XGate(1,-1).apply(state); // |0,2,0>
    qudiv::ZGate(1,5).apply(state);
    const qudiv::FGate f(1);
    auto inverse = f.adjoint();
    f.apply(state);
    inverse->apply(state);
}
```

`Gate::apply(StateVector&) const` borrows the state for a call. `Gate::adjoint() const` returns a new owning `std::unique_ptr<Gate>`. It can outlive the original. Each adjoint keeps the same ordered targets. Calling adjoint twice restores the original action. Invert a sequence by reversing call order and taking each adjoint. No gate stores a state pointer.

**Migration for derived classes.** Implement the new pure virtual `std::unique_ptr<Gate> adjoint() const override` in addition to the kernel. A self-adjoint subclass can return `std::make_unique<MyGate>(*this)`. The Phase 2 test probe illustrates this. Existing calls to XGate, ZGate and FGate remain valid. Rebuild consumers after upgrading.

## General dimensions

Let $D$ denote total state length, $d$ the target dimension and $\omega = e^{2\pi i/d}$. Each operation changes only the target digit. All support $d\ge 2$. The scratch column excludes the state and gate definition.

| Construction | Action on input digit $j$ | Adjoint | Apply time | Scratch |
|---|---|---|---|---|
| `IdentityGate(t)` | Leave every amplitude unchanged | Same | $O(1)$ | $O(1)$ |
| `XGate(t,m)` | Move to $(j+m)\bmod d$ | Opposite shift | $O(D)$ | $O(1)$ |
| `ZGate(t,n)` | Multiply by $\omega^{nj}$ | Conjugate phase | $O(D)$ | $O(d)$ |
| `FGate(t)` | Output row $k$ has coefficient $\omega^{jk}/\sqrt d$ | Use $-jk$ | $O(Dd)$ | $O(d)$ |
| `DiagonalGate(t,angles)` | Multiply by $e^{i\theta_j}$ | Negate angles | $O(D)$ | $O(1)$ |
| `MatrixGate(t,d,u)` | Output row $k$ has coefficient $U_{kj}$ | Conjugate transpose | $O(Dd)$ | $O(d)$ |

Signed powers accept the entire `std::int64_t` domain and default to one. Reduction occurs at application, so a gate can serve several dimensions. Zero residues return after target validation. X follows disjoint permutation cycles. Z adds a reduced exponent modulo $d$ per digit. Neither cost scales with the magnitude of the exponent.

## Supplying data

```cpp
#include <qudiv/gates/DiagonalGate.hpp>
#include <qudiv/gates/MatrixGate.hpp>
#include <qudiv/gates/IdentityGate.hpp>

int main() {
    qudiv::StateVector state(qudiv::QuantumRegister({3,2}));
    qudiv::IdentityGate(1).apply(state);
    qudiv::DiagonalGate(0,{0.0,0.2,-0.5}).apply(state);
    const qudiv::MatrixGate u(0,3,{
        0.0,   0.0, 1.0,
        {0,1}, 0.0, 0.0,
        0.0,   1.0, 0.0
    });
    u.apply(state);
    u.adjoint()->apply(state);
}
```

DiagonalGate takes a `const std::vector<double>&` of at least two angles. Its length fixes the required dimension. There is no raw complex diagonal overload. Construction stores $d$ exponentials in $O(d)$ time and space.

MatrixGate takes a target and dimension of type `std::size_t` and a `const std::vector<std::complex<double>>&`. Supply exactly $d^2$ finite entries in row-major order. The coefficient from digit j to digit k is `u[k*d+j]`. The example maps local digit zero to digit one with factor i. A transposed unitary can still pass validation, so callers must respect the layout.

Construction checks square-size overflow and every column inner product. The maximum absolute entry of $U^\dagger U-I$ must be at most `MatrixGate::unitarity_tolerance` ($10^{-12}$). Nonfinite residuals fail. This check costs $O(d^3)$ once and the private copy costs $O(d^2)$ space. No orthogonalization or normalization is performed. Both data-backed gates share immutable data with their adjoints. Matrix application buffers one output slice before writing it back. A composite system never needs a dense full-register operator.

Invalid parameters, shapes, unitarity or incompatible local dimensions raise `std::invalid_argument`. Out-of-range targets raise `std::out_of_range` on application. All checks precede mutation. Allocation exceptions may propagate. See [numerical conventions](CONVENTIONS.md).

## Qubit conveniences

These factories require a dimension-two target at application. They reuse MatrixGate or DiagonalGate. All take $O(D)$ application time and constant storage. Use XGate and ZGate directly for Pauli X and Z. Define $c=\cos(\theta/2)$ and $s=\sin(\theta/2)$. Matrix entries below are listed row by row.

| Factory | Entries or diagonal | Adjoint |
|---|---|---|
| `qubit::y(t)` | $[0,-i,i,0]$ | Y |
| `qubit::h(t)` | $[1,1,1,-1]/\sqrt 2$, equal to $F_2$ | H |
| `qubit::s(t)` | $\operatorname{diag}(1,i)$ | $P(-\pi/2)$ |
| `qubit::t(t)` | $\operatorname{diag}(1,e^{i\pi/4})$ | $P(-\pi/4)$ |
| `qubit::phase(t,theta)` | $\operatorname{diag}(1,e^{i\theta})$ | $P(-\theta)$ |
| `qubit::rx(t,theta)` | $[c,-is,-is,c]$ | $R_x(-\theta)$ |
| `qubit::ry(t,theta)` | $[c,-s,s,c]$ | $R_y(-\theta)$ |
| `qubit::rz(t,theta)` | $\operatorname{diag}(e^{-i\theta/2},e^{i\theta/2})$ | $R_z(-\theta)$ |

```cpp
#include <qudiv/gates/Qubit.hpp>

int main() {
    qudiv::StateVector state(qudiv::QuantumRegister({3,2}));
    qudiv::qubit::h(1).apply(state);
    qudiv::qubit::ry(1,0.6).apply(state);
    qudiv::qubit::rz(1,-0.2).apply(state);
}
```

The phase gate fixes digit zero while Rz rotates both components. The relation $P(\theta)=e^{i\theta/2}R_z(\theta)$ implies identical pure-state probabilities but generally different complex amplitudes. Keep this scalar when comparing operators.

[Six runnable demonstrations and Phase 2 examples](../examples)

## Multi-qudit operations

Include `<qudiv/gates/MultiQudit.hpp>`. Both operands must exist and differ. Nonadjacent subsystems and reversed positions are valid. Write $a,b$ for their digits and $d_t$ for the second radix.

| Construction | Action | Adjoint |
|---|---|---|
| `CSUMGate(c,t)` | Equal dimensions only. Add $a$ to $b$ modulo $d_t$. At dimension two this is CNOT. | Subtract $a$ |
| `CSUMGate::mixed(c,t)` | Target-radix addition allowing unequal dimensions | Subtract $a$ modulo $d_t$ |
| `ControlledPhaseGate(c,t)` | Multiply by $\exp(2\pi i ab/d_t)$ | Conjugate phase |
| `SwapGate(x,y)` | Exchange two equal-radix digits | Same |

A control digit of 3 shifts a qubit by 1 under mixed addition. The control is retained, so even repeated shifts for different values are reversible. The target radix determines the phase denominator. Swapping the roles can change a mixed-dimensional controlled phase. Each specialized gate takes $O(D)$ time. Controlled phase uses $O(d_t)$ temporary roots. The remaining specialized permutations use constant scratch. See the [qutrit example](../examples/entangle.cpp).

### Ordered joint matrices and explicit controls

`MatrixGate(ordered, m, entries)` accepts a nonempty vector of distinct targets. At application the product of their physical dimensions must equal $m$. List the most significant local digit first. For targets {2,0} in a (2,3,3) register the joint digit is $2j_2+j_0$. With {0,2} it becomes $3j_0+j_2$. Both axes use this order. Only the product is fixed by the gate. Check individual radices before reuse.

`matrix.controlled_by(c, value)` returns a MatrixGate sharing the validated coefficients. It acts only where the control digit equals value. Other amplitudes remain unchanged. Metadata lists the control first, followed by the original targets. The adjoint retains the condition. A second control or overlapping targets raise invalid_argument. An out-of-range condition raises out_of_range at application. Supply arbitrary unitaries through their matrices. This interface takes one equality condition and no arbitrary Gate callback.

```cpp
#include <qudiv/gates/MultiQudit.hpp>
#include <qudiv/gates/Qubit.hpp>

int main() {
    qudiv::StateVector state(qudiv::QuantumRegister({2,3,2}));
    qudiv::qubit::h(0).controlled_by(1,0).apply(state);
    qudiv::CSUMGate(0,2).apply(state);
    const qudiv::MatrixGate sign({2,0},4,{
        1,0,0,0,
        0,1,0,0,
        0,0,1,0,
        0,0,0,-1
    });
    sign.controlled_by(1,0).apply(state);
}
```

Row-major matrix validation uses the same tolerance as for single targets. Construction costs $O(m^3)$ time and $O(m^2)$ storage. The joint kernel precomputes physical offsets and scans spectator assignments. Application takes $O(Dm)$ time at worst and $O(m)$ scratch. A control never expands the supplied matrix. If all subsystems are targeted the caller must supply a full-size matrix.
