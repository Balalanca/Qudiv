# Pure states and entanglement

Include `<qudiv/Analysis.hpp>`. The [example](../examples/analysis.cpp) computes the local entropy of a shifted qutrit Bell pair.

## Preparation and comparisons

- `basis(reg,{1,2,0})` places unit amplitude on the given digit string. Dimensions and order come from the register.
- `bell(d,a,b)` prepares the sum over j of exp(2πiaj/d) |j,(j+b) mod d⟩ / √d. Both labels range from 0 to d−1. For d=2 the labels 00, 10, 01 and 11 give Φ+, Φ−, Ψ+ and Ψ− respectively. The default `bell()` is Φ+.
- `ghz(n,d)` prepares the equal positive superposition of |j⟩ repeated on n equal-dimensional wires. Defaults are three qubits. At least two parties are required.

For normalized pure states of identical register shape, `inner_product(a,b)` conjugates a. `overlap` gives its magnitude and `fidelity` the squared magnitude. Roundoff can affect the final digits. Compare individual amplitudes directly when phase matters. `equivalent(a,b,tol)` checks the Euclidean distance after aligning b with a via their inner product, default 1e-12. Different shapes return false for equivalence and throw for inner products. Rank and distance tolerances must be finite and nonnegative.

## Subsystems

```cpp
auto state = qudiv::ghz(3,3);
auto rho = qudiv::reduced_density(state,{2,0});
auto cut = qudiv::schmidt(state,{2,0});
double bits = qudiv::entanglement_entropy(state,{2,0});
```

The left digits follow the supplied order. The right digits follow original register order after those wires are removed. Each flat amplitude becomes a coefficient M(i,j) in those two bases. Duplicate or out-of-range wires are invalid.

`density(state)` returns the pure outer product. `reduced_density(state,keep)` computes MM† directly. `partial_trace(state,discard)` keeps the complement in register order. Keeping nothing gives a 1×1 trace. Read entries with `rho(i,j)`, size with `rho.dimension()` and the ascending spectrum with `rho.eigenvalues()`. No general mixed-state evolution is provided.

The thin SVD M = U diag(s) V† gives descending `cut.coefficients`. For term k the local kets are `cut.left[k]` and `cut.right[k]`, columns of U and conjugated V respectively. Multiply their entries directly in the tensor product. Phases and bases in degenerate subspaces are nonunique. Both partitions must be nonempty. The default left partition is {0}. All singular values are retained. `cut.rank(tol)` counts those strictly above an absolute cutoff of 1e-12 by default.

`von_neumann_entropy(rho)` sums −p log₂ p on the spectrum. Zero contributes zero. Values outside [0,1] by at most 1e-12 are clipped for entropy only. Larger violations throw. `entanglement_entropy` uses squared Schmidt coefficients of a pure state without the rank cutoff. In the example the entropy is log₂ 3 bits across the cut. The two retained qutrits alone are a separable mixture of equal digits. Entropy of that mixture alone does not establish entanglement between them.

## Numerical backend

[Eigen 3.4.0 source](https://gitlab.com/libeigen/eigen/-/archive/3.4.0/eigen-3.4.0.tar.bz2) provides complex Jacobi SVD and a self-adjoint eigensolver. CMake verifies the archive SHA-256, compiles private headers with EIGEN_MPL2_ONLY and installs Eigen's MPL 2.0 and BSD notices. Eigen remains under its own terms. No Eigen types appear in the public headers.

For an m by n reshape, reduction uses O(mn + m²) storage and O(m²n) contraction work. Full density storage is quadratic in total state dimension. Spectrum computation is cubic in retained dimension. Thin SVD work scales as O(mn min(m,n)). Near-zero singular values and entropy near pure states are sensitive to double precision. Compare reconstructions and spectra within tolerance.
