#include "pipeline.hpp"

#include <pybind11/pybind11.h>
#include <pybind11/stl.h>

#include <string>

namespace py = pybind11;

namespace {

bool geocode_csv_py(
    const std::string& centreline_path,
    const std::string& address_points_path,
    const std::string& input_csv,
    const std::string& output_csv,
    int primary_key_col,
    int secondary_key_col,
    int num_workers) {
    PipelineOptions opts{
        centreline_path,
        address_points_path,
        input_csv,
        output_csv,
        primary_key_col,
        secondary_key_col,
        num_workers,
    };
    py::gil_scoped_release release;
    return run_geocoding_pipeline(opts);
}

} // namespace

PYBIND11_MODULE(_core, m) {
    m.doc() = "Python bindings for geocoder_core";

    m.def(
        "geocode_csv",
        &geocode_csv_py,
        py::arg("centreline_path"),
        py::arg("address_points_path"),
        py::arg("input_csv"),
        py::arg("output_csv"),
        py::arg("primary_key_col") = 0,
        py::arg("secondary_key_col") = -1,
        py::arg("num_workers") = 4);
}