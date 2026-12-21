# Single-subsystem gate reference

Use the headers under `<qudiv/gates/>`. Each concrete gate class has a matching .hpp file. The eight functions in `qudiv::qubit` share `Qubit.hpp`. Names below assume `using namespace qudiv`. Targets are zero-based. Angles are finite doubles in radians. All operators act on column vectors.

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
| `ZGate(t,n)` | Multiply by $\omega^{nj}$ | Conjugate phase | $O(D)$ | $O(1)$ |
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
