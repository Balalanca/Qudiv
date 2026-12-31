#include <pybind11/complex.h>
#include <pybind11/numpy.h>
#include <pybind11/stl.h>
#include <qudiv/Analysis.hpp>
#include <qudiv/Protocols.hpp>
#include <qudiv/gates/FGate.hpp>
#include <qudiv/gates/IdentityGate.hpp>
#include <qudiv/gates/MultiQudit.hpp>
#include <qudiv/gates/Qubit.hpp>
#include <qudiv/gates/XGate.hpp>
#include <qudiv/gates/ZGate.hpp>
#include <cstring>

namespace py = pybind11;
using namespace pybind11::literals;
using namespace qudiv;

namespace {
using C = StateVector::Amplitude;
using Input = py::array_t<C, py::array::c_style | py::array::forcecast>;
using Index = std::size_t;
using Circuit = QuantumCircuit;

std::vector<C> copy_input(const Input& a, int rank) {
    if (a.ndim() != rank || (rank == 2 && a.shape(0) != a.shape(1)))
        throw py::value_error(rank == 1 ? "Expected a flat amplitude vector" : "Expected a square matrix");
    std::vector<C> values(static_cast<Index>(a.size()));
    if (!values.empty()) std::memcpy(values.data(),a.data(),values.size()*sizeof(C));
    return values;
}

template<class T>
py::array_t<T> array_copy(std::span<const T> data) {
    py::array_t<T> out(static_cast<py::ssize_t>(data.size()));
    if (!data.empty()) std::memcpy(out.mutable_data(),data.data(),data.size_bytes());
    return out;
}

py::dict histogram(const Histogram& counts) {
    py::dict out;
    for (const auto& [key,count] : counts) out[py::tuple(py::cast(key))] = count;
    return out;
}

template<class G>
py::class_<G,Gate> gate(py::module_& m, py::class_<Circuit>& circuit, const char* name) {
    py::class_<G,Gate> cls(m,name);
    circuit.def("add",[](Circuit& c,const G& g)->Circuit& { return c.add(g); },
                py::return_value_policy::reference_internal);
    return cls;
}
} // namespace

PYBIND11_MODULE(_native,m) {
    py::class_<QuantumRegister>(m,"QuantumRegister")
        .def(py::init<Wires>())
        .def("__len__",&QuantumRegister::size)
        .def_property_readonly("total_dimension",&QuantumRegister::total_dimension)
        .def("dimension",&QuantumRegister::dimension)
        .def("stride",&QuantumRegister::stride)
        .def("flat_index",[](const QuantumRegister& r,const Wires& digits){ return r.flat_index(digits); })
        .def("coordinates",[](const QuantumRegister& r,Index index){
            Wires digits(r.size());
            r.coordinates(index,digits);
            return digits;
        });
    py::class_<StateVector>(m,"StateVector")
        .def(py::init<const QuantumRegister&>())
        .def(py::init([](const QuantumRegister& r,const Input& a){ return StateVector(r,copy_input(a,1)); }))
        .def("__len__",&StateVector::size)
        .def_property_readonly("register",&StateVector::getRegister,py::return_value_policy::copy)
        .def_property_readonly("amplitudes",[](const StateVector& s){ return array_copy(s.amplitudes()); })
        .def("assign",[](StateVector& s,const Input& a){ s.assign_amplitudes(copy_input(a,1)); })
        .def("norm_squared",&StateVector::norm_squared)
        .def("probabilities",[](const StateVector& s,const Wires& targets){
            return array_copy<double>(Distribution(s,targets).probabilities());
        },"targets"_a=Wires{});
    py::class_<Gate>(m,"Gate")
        .def("adjoint",&Gate::adjoint)
        .def("apply",&Gate::apply)
        .def_property_readonly("targets",[](const Gate& g){
            return Wires(g.targets().begin(),g.targets().end());
        });
    py::class_<Circuit> circuit(m,"QuantumCircuit");
    gate<XGate>(m,circuit,"XGate").def(py::init<Index,std::int64_t>(),"target"_a,"power"_a=1);
    gate<ZGate>(m,circuit,"ZGate").def(py::init<Index,std::int64_t>(),"target"_a,"power"_a=1);
    gate<FGate>(m,circuit,"FGate").def(py::init<Index>());
    gate<IdentityGate>(m,circuit,"IdentityGate").def(py::init<Index>());
    gate<DiagonalGate>(m,circuit,"DiagonalGate").def(py::init<Index,const std::vector<double>&>());
    gate<MatrixGate>(m,circuit,"MatrixGate")
        .def(py::init([](const Wires& targets,const Input& a){
            const auto entries = copy_input(a,2);
            return MatrixGate(targets,static_cast<Index>(a.shape(0)),entries);
        }))
        .def("controlled_by",&MatrixGate::controlled_by);
    gate<CSUMGate>(m,circuit,"CSUMGate").def(py::init<Index,Index>()).def_static("mixed",&CSUMGate::mixed);
    gate<ControlledPhaseGate>(m,circuit,"ControlledPhaseGate").def(py::init<Index,Index>());
    gate<SwapGate>(m,circuit,"SwapGate").def(py::init<Index,Index>());
    m.def("y",&qubit::y).def("h",&qubit::h).def("s",&qubit::s).def("t",&qubit::t)
     .def("phase",&qubit::phase).def("rx",&qubit::rx).def("ry",&qubit::ry).def("rz",&qubit::rz);

    constexpr auto chain = py::return_value_policy::reference_internal;
    circuit.def(py::init<Wires>()).def(py::init<const QuantumRegister&>())
        .def("__len__",&Circuit::size)
        .def_property_readonly("register",&Circuit::getRegister,py::return_value_policy::copy)
        .def("depth",&Circuit::depth).def("inverse",&Circuit::inverse).def("compose",&Circuit::compose)
        .def("x",&Circuit::x,"target"_a,"power"_a=1,chain)
        .def("z",&Circuit::z,"target"_a,"power"_a=1,chain)
        .def("f",&Circuit::f,chain).def("csum",&Circuit::csum,chain)
        .def("run",[](Circuit snapshot,std::optional<StateVector> initial){
            // Both arguments are owned snapshots before releasing the GIL.
            py::gil_scoped_release release;
            return initial ? snapshot.run(*initial) : snapshot.run();
        },"initial"_a=py::none());

    py::class_<Engine>(m,"Engine").def(py::init<std::uint64_t>(),"seed"_a);
    py::class_<Distribution>(m,"Distribution")
        .def(py::init<const StateVector&,Outcome>(),"state"_a,"targets"_a=Wires{})
        .def("probabilities",[](const Distribution& d){ return array_copy<double>(d.probabilities()); })
        .def("sample",py::overload_cast<Engine&>(&Distribution::sample,py::const_))
        .def("histogram",[](const Distribution& d,Engine& rng,Index shots){
            return histogram(d.sample(rng,shots));
        });
    m.def("measure",&measure,"state"_a,"rng"_a,"targets"_a=Wires{}).def("collapse",&collapse);
    py::class_<Shot>(m,"Shot").def_readonly("state",&Shot::state).def_readonly("records",&Shot::records);
    py::class_<ShotCircuit>(m,"ShotCircuit")
        .def(py::init<const QuantumRegister&>()).def("append",&ShotCircuit::append,chain)
        .def("measure",&ShotCircuit::measure,"targets"_a=Wires{},chain)
        .def("if_equal",&ShotCircuit::if_equal,chain).def("run",&ShotCircuit::run)
        .def("run_shots",[](const ShotCircuit& program,const StateVector& input,Engine& rng,Index shots){
            return histogram(program.run_shots(input,rng,shots));
        });

    m.def("basis",&basis).def("bell",&bell,"d"_a=2,"phase"_a=0,"shift"_a=0)
     .def("ghz",&ghz,"parties"_a=3,"d"_a=2)
     .def("inner_product",&inner_product).def("overlap",&overlap).def("fidelity",&fidelity)
     .def("equivalent",&equivalent,"a"_a,"b"_a,"tolerance"_a=1e-12);
    py::class_<DensityMatrix>(m,"DensityMatrix")
        .def("numpy",[](const DensityMatrix& rho){
            const auto n = static_cast<py::ssize_t>(rho.dimension());
            py::array_t<C> result({n,n});
            for (py::ssize_t i=0; i<n; ++i)
                for (py::ssize_t j=0; j<n; ++j) result.mutable_at(i,j)=rho(i,j);
            return result;
        }).def("eigenvalues",&DensityMatrix::eigenvalues);
    m.def("density",&density).def("partial_trace",&partial_trace)
     .def("reduced_density",&reduced_density).def("von_neumann_entropy",&von_neumann_entropy);
    py::class_<Schmidt>(m,"Schmidt")
        .def_readonly("coefficients",&Schmidt::coefficients).def_readonly("left",&Schmidt::left)
        .def_readonly("right",&Schmidt::right).def("rank",&Schmidt::rank,"tolerance"_a=1e-12);
    m.def("schmidt",[](StateVector state,Wires left){
        py::gil_scoped_release release;
        return schmidt(state,left);
    },"state"_a,"left"_a=Wires{0});
    m.def("entanglement_entropy",[](StateVector state,Wires left){
        py::gil_scoped_release release;
        return entanglement_entropy(state,left);
    },"state"_a,"left"_a=Wires{0});
    py::class_<protocols::Teleportation>(m,"Teleportation")
        .def_readonly("receiver",&protocols::Teleportation::receiver)
        .def_readonly("classical",&protocols::Teleportation::classical);
    m.def("encode_bits",&protocols::encode_bits).def("decode_bits",&protocols::decode_bits)
     .def("recover_bits",&protocols::recover_bits).def("encode_pair",&protocols::encode_pair)
     .def("decode_pair",&protocols::decode_pair).def("teleport",&protocols::teleport);
}
