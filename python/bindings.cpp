#include "GeocodingEngine.hpp"

#include <pybind11/pybind11.h>
#include <pybind11/stl.h>

#include <filesystem>
#include <string>

namespace py = pybind11;
namespace fs = std::filesystem;

namespace {

bool geocode_csv_file(
    const std::string& centreline_path,
    const std::string& address_points_path,
    const std::string& input_csv,
    const std::string& output_csv,
    const std::string& primary_key,
    const std::string& secondary_key,
    int num_workers) {
    if (num_workers <= 0) {
        throw std::invalid_argument("num_workers must be > 0");
    }

    GeocodingEngine engine;
    bool initialized = false;
    {
        py::gil_scoped_release release;
        initialized = engine.initialize(centreline_path, address_points_path);
    }
    if (!initialized) {
        return false;
    }

    // Hook into your existing CSVReader / CSVWriter / worker pipeline here
    // once GeocodingEngine / multithread exposes a library-level run() entry point
    // instead of hardcoding paths inside main.cpp.
    (void)input_csv;
    (void)output_csv;
    (void)primary_key;
    (void)secondary_key;
    return true;
}

} // namespace

PYBIND11_MODULE(_core, m) {
    m.doc() = "Python bindings for geocoder_core";

    py::class_<GeocodingEngine>(m, "GeocodingEngine")
        .def(py::init<>())
        .def(
            "initialize",
            [](GeocodingEngine& self, const std::string& centreline, const std::string& address_points) {
                py::gil_scoped_release release;
                return self.initialize(centreline, address_points);
            },
            py::arg("centreline_path"),
            py::arg("address_points_path"));

    m.def(
        "geocode_csv",
        &geocode_csv_file,
        py::arg("centreline_path"),
        py::arg("address_points_path"),
        py::arg("input_csv"),
        py::arg("output_csv"),
        py::arg("primary_key"),
        py::arg("secondary_key") = "",
        py::arg("num_workers") = 4);
}