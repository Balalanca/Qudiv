# Computational-basis measurement

Include `<qudiv/Measurement.hpp>`. The [qutrit example](../examples/measurement.cpp) prepares a correlated pair, reads the first digit and resets the second with a conditional shift.

```cpp
qudiv::QuantumCircuit pair({3,3});
auto state = pair.f(0).csum(0,1).run();
qudiv::Engine rng(42);
qudiv::Distribution prior(state, {1});
auto counts = prior.sample(rng, 1000);
auto first = qudiv::measure(state, rng, {0});
auto second = qudiv::measure(state, rng, {1}); // equals first
```

## Exact probabilities and sampling

A Distribution owns a snapshot. Its `probabilities()` borrows the vector of Born weights. Omit targets or pass {} for the full register. Otherwise give distinct in-range indices, most significant first. For dimensions (2,3,2), targets {2,1} give bin 3c+b for outcome {c,b}, summed over the first qubit. A single target produces a one-digit vector. Histograms map digit vectors to counts, omitting unobserved values.

`sample(rng)` returns one label. `sample(rng,n)` draws n times with replacement, leaving amplitudes intact. Zero shots give an empty map. Pass the engine by reference to advance the stream. Recreate it with the same seed to replay the same sequence of calls for identical probabilities. Each draw uses the top 53 bits of one mt19937_64 output and the first cumulative weight strictly above the scaled draw. Floating-point changes near bin boundaries can affect replay across platforms. Very small weights may underflow or disappear in cumulative rounding.

## Projection

`measure(state,rng,targets)` samples and projects in place. `collapse(state,targets,digits)` selects a specified outcome and returns its pre-projection probability. For example, on a fresh pair above, `qudiv::collapse(state,{0},{2})` returns approximately 1/3 and leaves the pair in |22⟩. A zero weight raises std::domain_error. Invalid labels and targets throw before replacement. Norm error above 1e-12 is rejected. No probability threshold discards small positive bins.

For D amplitudes, k selected wires and M labels, building a distribution costs O(Dk+M) time and O(M+k) auxiliary space for explicit targets. Full-register construction takes O(D) time. Drawing costs O(log M+k) before histogram insertion. Projection also needs O(D) temporary amplitudes.

## Mid-circuit execution

A ShotCircuit sequences validated unitary QuantumCircuit blocks and projective instructions. Construct it from a QuantumRegister, then chain:

- `append(block)` stores a copy or moves a temporary.
- `measure(targets)` appends an instruction that projects and records one digit vector at execution time.
- `if_equal(index,digits,block)` executes a block only on exact equality with an earlier zero-based measurement record. The index counts measurements only. Invalid dimensions, forward reads and malformed comparisons fail while building the program.

`run(initial,rng)` returns a Shot with final state and chronological records. `run_shots(initial,rng,n)` repeats the entire program from fresh copies of the input, advancing the same engine and counting only the last measurement per shot. It requires a measurement. There is no implicit final readout. Use individual runs to retain full histories. Shot programs have no inverse. The original QuantumCircuit API remains unchanged.
