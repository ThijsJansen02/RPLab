#include <pybind11/pybind11.h>
#include <pybind11/numpy.h>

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

		///Filter Array bidings

		m.def("print", [](py::object obj) {
			std::string str = py::str(obj);

			PH::Engine::INFO << str.c_str();

		});

		m.def("println", [](py::object obj) {
			std::string str = py::str(obj);

			PH::Engine::INFO << str.c_str() << "\n";

			});

		py::enum_<FilterType>(m, "FilterType")
			.value("LOWPASS", FilterType::LOWPASS)
			.value("HIGHPASS", FilterType::HIGHPASS)
			.value("BANDSTOP", FilterType::NOTCH)
			.value("COMPLEX", FilterType::COMPLEX)
			.value("ALLPASS", FilterType::ALLPASS)
			.value("NOTCH", FilterType::NOTCH)
			.value("RESONANCE_ANTI_RESONANCE", FilterType::RESONANCE_ANTI_RESONANCE)
			.value("COEFFICIENTS", FilterType::COEFFICIENTS);

		py::class_<IIRFilter::CQG>(m, "CQG")
			.def_readwrite("cutoff", &IIRFilter::CQG::cutoff)
			.def_readwrite("gain", &IIRFilter::CQG::Gain)
			.def_readwrite("Qfactor", &IIRFilter::CQG::Qfactor);

		py::class_<IIRFilter::RAP>(m, "RAP")
			.def_readwrite("cutoff", &IIRFilter::RAP::cutoff)
			.def_readwrite("Qfactor", &IIRFilter::RAP::Qfactor)
			.def_readwrite("a_cutoff", &IIRFilter::RAP::a_cutoff)
			.def_readwrite("a_Qfactor", &IIRFilter::RAP::a_Qfactor);

		py::class_<IIRFilter::Params>(m, "Params")
			.def_readwrite("cqg", &IIRFilter::Params::cqg)
			.def_readwrite("rap", &IIRFilter::Params::rap);

		py::class_<IIRFilter>(m, "IIRFiler")
			.def_readwrite("type", &IIRFilter::type)
			.def_readwrite("params",  &IIRFilter::params);

		bind_array<IIRFilter>(m, "IIRfilterarray");

		py::class_<FilterArray>(m, "FilterArray")
			.def_readwrite("filters", &FilterArray::filters);

		m.def("getFilterArray", [](const char* name) -> FilterArray* {
			return LabCore::getAssetLibrary()->getAssetByReference<FilterArray>(name);
			}, py::return_value_policy::reference);

		///Engine String bindings
		py::class_<PH::Engine::String>(m, "String")
			.def("__str__", [](const PH::Engine::String& s) {
				return s.getC_Str();
				})

			.def("__repr__", [](const PH::Engine::String& s) {
				return "RPLab.String('" + std::string(s.getC_Str()) + "')";
				})

			.def("__len__", &PH::Engine::String::getLength)

			.def("__eq__", [](const PH::Engine::String& a, const PH::Engine::String& b) {
					return Base::stringCompare(a.getC_Str(), b.getC_Str());
				});

		bind_array<PH::Engine::String>(m, "StringArray");

		///Data Frama bindings
		py::class_<DataFrame>(m, "DataFrame")
			.def_property_readonly("columns",
				[](const DataFrame& self) {
					py::list result;

					for (const auto& name : self.columnnames)
						result.append(name.getC_Str());
					return result;
				})

			.def_readonly("nrows", &DataFrame::rowcount)
			.def_readonly("ncols", &DataFrame::columncount)

			.def("__getitem__", [](DataFrame& self, size_t index) {
			return py::array(
				py::dtype::of<double>(),
				{ self.rowcount },
				{ sizeof(double) },
				self.dataframe.raw() + index * self.rowcount,
				py::cast(&self)
			);
				})

			.def("__getitem__", [](DataFrame& self, const std::string& name) {
			int32 index = getColumnIndex(&self, name.c_str());

			if (index >= self.columncount || index < 0)
				throw py::key_error("Column not found: " + name);

				return py::array(
					py::dtype::of<double>(),
					{ self.rowcount },
					{ sizeof(double) },
					self.dataframe.raw() + index * self.rowcount,
					py::cast(&self)
				);
			})


			.def("to_numpy", [](DataFrame& self) {
				return py::array(
					py::dtype::of<double>(),
					{ self.columncount, self.rowcount },
					{ self.rowcount * sizeof(double), sizeof(double) },
					self.dataframe.raw(),
					py::cast(&self)
				);
			});

		m.def("getDataFrame", [](const char* name)->DataFrame* {

			return LabCore::getAssetLibrary()->getLoadedAssetByReference<DataFrame>(name);

			});

	}


}