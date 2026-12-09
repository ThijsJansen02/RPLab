#include <pybind11/pybind11.h>
#include <LabCore/LabCoreAPI.h>
#include <Engine/Engine.h>

namespace py = pybind11;
using namespace PH;

#include "../assets/FilterArray.h"
#include "../assets/DataFrame.h"


namespace RPLab {

	template<typename T>
	void bind_array(py::module& m, const char* name) {
		py::class_<Engine::ArrayList<T>>(m, name)

			.def(py::init([]() {
			// Custom initialization logic
			return Engine::ArrayList<T>::create(1);
				}))

			.def("__len__", &Engine::ArrayList<T>::getCount)
			.def("__getitem__", [](Engine::ArrayList<T>& a, size_t i) -> T& {

			if (i >= a.getCount()) {
				throw py::index_error();
			}
			return a[i];
				}, py::return_value_policy::reference_internal)

			.def("__setitem__", [](Engine::ArrayList<T>& a, size_t i, const T& v) {
			if (i >= a.getCount()) {
				throw py::index_error();
			}
			a[i] = v;
				});
	}

	void initRPPython() {

		//python module test
		PyObject* raw = PH::LabCore::createPythonModule("RPLab");
		py::module_ m = py::reinterpret_steal<py::module_>(raw);

		m.def("print", [](py::object obj) {
			std::string str = py::str(obj);

			PH::Engine::INFO << str.c_str();

		});

		py::enum_<FilterType>(m, "FilterType")
			.value("LOWPASS", FilterType::LOWPASS)
			.value("HIGHPASS", FilterType::HIGHPASS)
			.value("BANDSTOP", FilterType::NOTCH)
			.value("COMPLEX", FilterType::COMPLEX)
			.value("ALLPASS", FilterType::ALLPASS)
			.value("RESONANCE_ANTI_RESONANCE", FilterType::RESONANCE_ANTI_RESONANCE)
			.value("COEFFICIENTS", FilterType::COEFFICIENTS);

		py::class_<IIRFilter::CQG>(m, "CQG")
			.def_readwrite("cutoff", &IIRFilter::CQG::cutoff)
			.def_readwrite("gain", &IIRFilter::CQG::Gain)
			.def_readwrite("Qfactor", &IIRFilter::CQG::Qfactor);

		py::class_<IIRFilter>(m, "IIRFiler")
			.def_readwrite("type", &IIRFilter::type);
		//	.def_readwrite("CQG", (IIRFilter::CQG*) & IIRFilter::params);

		bind_array<IIRFilter>(m, "IIRfilterarray");

		py::class_<FilterArray>(m, "FilterArray")
			.def_readwrite("filters", &FilterArray::filters);

		m.def("getFilterArray", [](const char* name) -> FilterArray& {
			return *LabCore::getAssetLibrary()->getAssetByReference<FilterArray>(name);
			}, py::return_value_policy::reference);
	}


}