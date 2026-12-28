# Reproducing the ideal dense-coding experiments

Qudiv decoded **214 of 214** labels correctly. All raw wire outcomes, recovered messages and pass flags matched the [reference CSV](https://github.com/Balalanca/Generalized-Superdense-Coding/blob/6a49dfaff7eb9c26dc42bf8f05c410f4dadede9d/results/simulated/messages.csv). The [reference implementation](https://github.com/Balalanca/Generalized-Superdense-Coding/blob/6a49dfaff7eb9c26dc42bf8f05c410f4dadede9d/src/superdense_coding/protocols.py) fixes the wire and message conventions. These are ideal C++ statevector simulations. The [historical hardware experiments](https://github.com/Balalanca/Generalized-Superdense-Coding/blob/6a49dfaff7eb9c26dc42bf8f05c410f4dadede9d/docs/hardware.md) are separate. No hardware was run.

## Reproduce

From the repository root with Ninja and a C++20 development shell, save the linked CSV as build/reference.csv after configuring. The comparison uses only Python 3's standard library. The native executable independently verifies the ideal predictions without Python.

```sh
cmake --preset release
cmake --build --preset release
ctest --preset release -R 'protocols|dense_coding|teleportation|grover'
build/release/dense_coding > build/messages.csv
python examples/compare_messages.py build/reference.csv build/messages.csv
```

Append .exe on Windows. Use UTF-8 output redirection, for example PowerShell 7.4 or newer. [dense_coding.cpp](../examples/dense_coding.cpp) takes the most probable joint outcome, records its Born weight p and checks each signal against a separately constructed analytic vector. The CSV's cross column is the largest absolute inner product with an earlier signal in the same alphabet, zero for the first. The comparison rejects missing, duplicate or reordered cases, failed labels and errors at or above 1e-12.

Observed maxima on MSVC x64 Release, 2026-12-28. Probability differences compare with unity and the reference CSV respectively. Overlap error is the distance of the absolute analytic overlap from one. Amplitude error compares complex entries directly.

| Family | Cases | Probability error | Reference difference | Overlap error | Cross overlap | Amplitude error |
|---|---:|---:|---:|---:|---:|---:|
| Standard | 4 | 4.44e-16 | 0 | 2.22e-16 | 6.12e-17 | 8.66e-17 |
| Qudit | 90 | 8.88e-16 | 4.44e-16 | 4.44e-16 | 1.55e-16 | 9.25e-16 |
| GHZ | 120 | 4.44e-16 | 0 | 2.22e-16 | 6.12e-17 | 8.66e-17 |

## Encoding and decoding

Include `<qudiv/Protocols.hpp>` and use namespace `qudiv::protocols`. Encoders return the transmitted joint state. Decoders return the state before readout. Use Distribution for probabilities or measure for a single shot.

- Standard messages are (phase, shift). `decode_bits(encode_bits({1,0}))` yields |10⟩ up to global phase. Alice applies Z then X as selected. The inverse Bell preparation returns the bits in wire order.
- Generalized messages are (m,n) = (shift, phase). `decode_pair(encode_pair(3,2,1))` yields |2,1⟩. Alice applies XᵐZⁿ on wire zero. The signal is the normalized sum of ωⁿʲ |j+m,j⟩ over j modulo d. Subtracting wire one from zero extracts m, then inverse Fourier on wire one extracts n. The base pair uses bell(d) with both labels zero. The labelled bell helper places its shift on the second wire. Dimensions 2 through 6 contribute 4, 9, 16, 25 and 36 cases. The standard and d=2 alphabets are counted separately because their labels and decoders differ.
- For N ≥ 3, `encode_bits` accepts N−1 shifts followed by one phase bit. Sender zero alone applies the phase before the shifts. The untouched last qubit distinguishes the two complementary strings. Inverse fan-out and Hadamard yield (phase, s₀ XOR s₁, …, s₀ XOR sₙ₋₂, s₀). Pass these digits to `recover_bits`. For example 101 gives 111 and recovers 101. Sizes 3 through 6 contribute 8, 16, 32 and 64 cases.

## Teleportation and search

[teleport(input,rng)](../examples/teleportation.cpp) accepts a normalized single qudit. The simulation initializes |ψ,0,0⟩, prepares the shared pair on wires 1 and 2, subtracts the input digit x from Alice's pair digit j, and applies inverse Fourier on wire 0. For outcomes (a,b), b = j−x, the unnormalized receiver amplitude at x+b is αₓ ω⁻ᵃˣ / d. Each branch has probability 1/d². Two projective measurements trigger X⁻ᵇ then Zᵃ on Bob. The returned receiver ket comes from the corrected branch. The classical field records both digits.

Tests cover 512 seeded random complex inputs per dimension from 2 through 6, every correction outcome, and basis states. Fidelity is squared overlap. The three-wire state requires d³ complex amplitudes. Dense coding grows exponentially with sender count. The exhaustive overlap comparison retains a whole signal basis and is intended for small alphabets.

[Grover search](../examples/grover.cpp) uses one four-level system. One oracle sign flip and a Fourier-based reflection about the uniform state send all amplitude to the marked level. The executable verifies all four choices.
