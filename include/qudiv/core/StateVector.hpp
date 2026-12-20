#pragma once

#include <vector>
#include <cstddef>
#include <complex>
#include <qudiv/core/QuantumRegister.hpp>

namespace qudiv {

	class StateVector {
	private:
		std::vector<std::complex<double>> amplitudes;
		QuantumRegister reg;
		void check_normalization() const;

	public:
		StateVector(const QuantumRegister& reg);
		
		StateVector(const QuantumRegister& reg, std::vector<std::complex<double>> amplitudes);

		std::size_t size() const;

		std::complex<double> amplitude(std::size_t index) const;

		std::complex<double>& amplitude(std::size_t index);

		void assign_amplitudes();

		const QuantumRegister& getRegister() const;
	};

}
