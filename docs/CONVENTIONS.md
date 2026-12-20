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
