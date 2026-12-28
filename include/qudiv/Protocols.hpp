#pragma once
#include <qudiv/Measurement.hpp>

namespace qudiv::protocols {

// Two bits: phase, shift. Three or more: sender shifts, then shared phase.
StateVector encode_bits(const Outcome& bits);
StateVector decode_bits(const StateVector& signal);
Outcome recover_bits(const Outcome& wires);

// Alice applies X^shift Z^phase. Decoded wire order is (shift, phase).
StateVector encode_pair(std::size_t d, std::size_t shift, std::size_t phase);
StateVector decode_pair(const StateVector& signal);

struct Teleportation {
    Outcome classical;
    StateVector receiver;
};

Teleportation teleport(const StateVector& input, Engine& rng);

} // namespace qudiv::protocols
