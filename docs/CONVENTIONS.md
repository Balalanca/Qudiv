# Mathematical and numerical conventions

## Tensor order and storage

Subsystem indices start at zero. The first ket is the most significant factor in $|j_0\rangle \otimes \cdots \otimes |j_{n-1}\rangle$. For dimensions $d_i \ge 2$ and digits $0 \le j_i < d_i$, define

$$
D=\prod_i d_i,\qquad s_i=\prod_{k>i} d_k,\qquad
p=\sum_i j_i s_i,\qquad j_i=\lfloor p/s_i\rfloor\bmod d_i.
$$

The empty product is one. For $(2,3,4)$ the strides are $(12,4,1)$, so $|1,2,3\rangle$ occupies slot $12+8+3=23$. The last factor varies fastest. A gate on the middle factor groups slots $(0,4,8)$, $(1,5,9)$ and so on. Each group fixes the two spectator digits. Future adapters must explicitly map wire order and basis labels before exchanging arrays with Qiskit.

## Local operators

For target dimension $d$ take $\omega=\exp(2\pi i/d)$. The column for input $j$ specifies the output ket.

$$
X|j\rangle=|(j+1)\bmod d\rangle,\qquad
Z|j\rangle=\omega^j |j\rangle,\qquad
F|j\rangle=\frac{1}{\sqrt d}\sum_{k=0}^{d-1}\omega^{jk}|k\rangle.
$$

The Fourier sign is positive. $F^2$ reverses the digit modulo $d$ and $F^4=I$. Calls act in chronological order on column vectors. Applying X and then Z gives $ZX=\omega XZ$. To represent $X_d^m Z_d^n$ in [the thesis section on generalized quantum operations](https://github.com/Balalanca/Generalized-Superdense-Coding/blob/main/thesis/chapters/04_qudits.tex), apply Z first $n$ times, then X $m$ times.

## Precision policy

Each slot is a complex double (two double components). On initialization from data and full replacement, reject incorrect lengths, nonfinite components, nonfinite squared norms and

$$
\left|\sum_p|\alpha_p|^2-1\right|>10^{-12}.
$$

The bound is absolute on squared norm. Compensated summation reduces loss of small terms. Accepted input is preserved. The zero ket is constructed exactly. Kernels do no automatic normalization or full scans. Measure drift explicitly with `norm_squared()` and check finiteness. Investigate excess drift against an independent reference before trusting results. No error bound is promised for arbitrary depth or dimensions. New matrix tests compare real and imaginary parts separately within $10^{-12}$. Original gate regressions retain the complex absolute tolerance $10^{-9}$.

Two normalized kets related by one common factor $e^{i\theta}$ represent the same pure physical state. A relative phase between components can change interference. Comparing operator conventions therefore uses raw complex amplitudes even when a global phase would be physically irrelevant. To compare pure states physically one can instead check whether the magnitude of the inner product is close to one. This describes the criterion only.

## Signed powers and adjoints

Write $m,n$ as signed 64-bit integers. For a target of dimension $d$ reduce each to the unique residue in $[0,d)$. The adjoint uses the opposite residue. Never negate the minimum signed integer.

$$
X^m|j\rangle=|(j+m)\bmod d\rangle,\qquad
Z^n|j\rangle=\omega^{nj}|j\rangle,\qquad
Z^nX^m=\omega^{mn} X^mZ^n.
$$

For the forward Fourier sign above, $(F^\dagger)_{kj}=\omega^{-jk}/\sqrt{d}$. In $F^2$ the intermediate sum over roots of unity vanishes unless $j+k=0\pmod d$, giving digit reversal. Repeating reversal gives $F^4=I$.

## Local data and rotations

Angles are finite radians. Diagonal entries are $e^{i\theta_j}$. A row-major matrix acts as $b_k=\sum_j U_{kj}a_j$ on each spectator slice. The adjoint conjugates and transposes. Validation requires finite entries and finite column inner products with $\max_{i,j}|(U^\dagger U-I)_{ij}|\le 10^{-12}$. This entrywise absolute bound is independent of the state normalization check. It is not a bound on accumulated evolution error. Phase 3 reference tests compare complex differences by magnitude within $10^{-12}$ and check known scalar factors explicitly.

For qubits, $R_a(\theta)=\exp(-i\theta\sigma_a/2)$. A full turn produces $-I$ and two turns produce $I$. The relation $P(\theta)=e^{i\theta/2}R_z(\theta)$ preserves probabilities but changes the overall phase. See the [gate reference](GATES.md).

## Joint operations

In an ordered list of targets the first listed factor is locally most significant, even when it comes last in register order. Spectators remain fixed in every slice. Equality-controlled matrices implement $I+|v\rangle\langle v|\otimes(U-I)$ on control and ordered targets. Relative phases between the active and inactive sectors are observable.

Equal-radix CSUM preserves $a$ and adds it to $b$ modulo $d$. Mixed addition explicitly uses $d_t$ instead. Controlled phase uses $\exp(2\pi i ab/d_t)$ and its adjoint negates the exponent. SWAP requires equal dimensions. See [gate usage](GATES.md#multi-qudit-operations).

## Circuit order and depth

For gates appended in order $U_1,\ldots,U_n$, execution produces $U_n\cdots U_1|\psi\rangle$. Chronological composition A then B realizes $BA$. Inversion applies adjoints in reverse chronological order. Empty circuits are the identity. Initial states and composed circuits require the same ordered dimensions. Logical depth counts dependencies on every operand including controls, without commuting or cancelling gates. See [circuit semantics](CIRCUITS.md).

## Measurement

For ordered targets T and label y, sum |αⱼ|² over basis indices j with digits j[T] = y. The first requested digit has highest significance. Empty T denotes all wires in register order. For p(y) > 0, replace matching amplitudes by αⱼ/√p(y) and all others by zero. Relative phase within the selected subspace survives. Impossible outcomes cannot be postselected. See [measurement semantics](MEASUREMENT.md) for the numerical and random sampling policies.

## State analysis

The inner product conjugates the first state. Overlap is its magnitude and fidelity its squared magnitude. Bell labels specify phase on wire zero and shift on wire one. Ordered retained wires form the rows of the coefficient matrix M. Trace out columns by forming MM†. In M = UΣV† the right Schmidt kets are conjugated columns of V. Entropies use base two. See [analysis conventions and cutoffs](ANALYSIS.md).

## Protocol labels

Standard labels are phase then shift. Generalized pair labels are shift then phase with both operators on Alice. GHZ messages end with a single phase bit after the sender shifts. Read measured digits in register order before classical recovery. Teleportation uses inverse Fourier on the input and corrects by applying negative shift before positive phase. See [derivations and data](PROTOCOLS.md).

## Independent comparisons

For n qubits map wire t to Qiskit wire n−1−t and keep the flat vector in place. NumPy uses row-major tensors in Qudiv order. The [validation report](VALIDATION.md) distinguishes short-circuit absolute error, global phase, statistical fluctuations and long-run drift. The 1e-10 drift regression ceiling does not relax the 1e-12 state acceptance limit.

## Numerical kernels

The direct Fourier kernel indexes roots by modular addition, with conjugate pairs and an exact real midpoint for even radices. Dimension two uses the normalized sum and difference for both directions. Clock and controlled-phase gates share the root convention. These algebraically equivalent operations can change floating-point residuals. The [performance report](PERFORMANCE.md) records new measurements against the [Phase 9 baseline](VALIDATION.md).

## Python arrays

The [Python interface](PYTHON.md) preserves native digit order and phase conventions. Reshape amplitudes to register dimensions in NumPy C order. Inputs copy into validated native storage. Returned complex128 amplitudes and density matrices and float64 probabilities are writable snapshots. Invalid numerical inputs raise ValueError.
