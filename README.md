# Qudiv

**A C++ library for higher-dimensional quantum circuit simulation**

Qudiv is an ongoing project exploring the numerical simulation of quantum systems beyond the conventional two-dimensional qubit framework.

The project is motivated by my academic interests in quantum mechanics, quantum information theory and the mathematical structure of higher-dimensional quantum systems.

## Mathematical Background

While conventional quantum computing is based on qubits, a qudit is a quantum system with an arbitrary finite dimension $d$.

A general pure qudit state is represented as

$$
|\psi\rangle = \sum_{j=0}^{d-1}\alpha_j|j\rangle,
\qquad \sum_{j=0}^{d-1}|\alpha_j|^2=1.
$$

For a composite quantum system with subsystem dimensions $d_1,\ldots,d_n$, the total Hilbert space dimension is

$$
D=\prod_{i=1}^{n}d_i.
$$

Qudiv aims to provide a numerical framework for working with these generalized quantum systems.

## Current Implementation

- Quantum registers with arbitrary subsystem dimensions.
- Mixed-dimensional composite quantum systems.
- Complex-valued state vector representation.
- Computational basis initialization.
- Generalized quantum gate architecture.
- Dimension and overflow validation.
- Automated unit tests for registers, state vectors and gates.

### Implemented Quantum Gates

| Gate | Mathematical action |
|---|---|
| Generalized Pauli X | $X\vert j\rangle=\vert(j+1)\bmod d\rangle$ |
| Generalized Pauli Z | $Z\vert j\rangle=\omega^j\vert j\rangle$ |
| Quantum Fourier Transform | $F\vert j\rangle=\frac{1}{\sqrt d}\sum_{k=0}^{d-1}\omega^{jk}\vert k\rangle$ |

Here, $\omega=e^{2\pi i/d}$ is the primitive $d$-th root of unity.

The generalized Pauli operators satisfy the Weyl commutation relation:

$$
ZX=\omega XZ.
$$

## Repository Structure

```text
Qudiv/
├── QuantumRegister.hpp / .cpp
├── StateVector.hpp / .cpp
├── Gate.hpp / .cpp
├── XGate.hpp / .cpp
├── ZGate.hpp / .cpp
├── FGate.hpp / .cpp
├── test_register.cpp
├── test_stateVector.cpp
├── test_gates.cpp
├── test_utils.hpp
├── main.cpp
└── Qudiv.slnx
```

## Getting Started

Clone the repository:

```bash
git clone https://github.com/Balalanca/Qudiv.git
cd Qudiv
```

Open `Qudiv.slnx` in Microsoft Visual Studio with C++ development support installed.

The project is currently developed and tested using the Visual Studio C++ environment.

## Development Roadmap

- [x] Quantum register abstraction
- [x] State vector representation
- [x] Generalized Pauli X gate
- [x] Generalized Pauli Z gate
- [x] Quantum Fourier gate
- [x] Core unit testing
- [ ] Controlled-SUM gate
- [ ] Quantum circuit abstraction
- [ ] Measurement and probability sampling
- [ ] Generalized Bell state preparation
- [ ] Qudit superdense coding
- [ ] Python bindings
- [ ] Qiskit interoperability
- [ ] Cross-platform build support
- [ ] Performance benchmarking

## Research Motivation

Higher-dimensional quantum systems offer an interesting framework for studying quantum information encoding, generalized entanglement and communication protocols.

This project builds upon topics explored during my undergraduate thesis at the University of Pavia:

[Generalized Superdense Coding in Higher-Dimensional and Multipartite Quantum Systems](https://github.com/Balalanca/Generalized-Superdense-Coding) · [Thesis PDF](https://github.com/Balalanca/Generalized-Superdense-Coding/blob/main/thesis/compiled.pdf)

Qudiv extends these interests towards the development of a general-purpose numerical simulation framework.

## Project Status

**Active development — early-stage implementation.**

The current focus is mathematical correctness, extensibility and numerical validation before higher-level circuit functionality and performance optimization.
