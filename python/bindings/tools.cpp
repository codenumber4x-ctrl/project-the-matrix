// What the Python scripts for tools and results need beside the commands: whole fields as numpy arrays.
#include <nanobind/nanobind.h>
#include <nanobind/ndarray.h>
#include <nanobind/stl/filesystem.h>
#include <nanobind/stl/string.h>
#include <nanobind/stl/vector.h>

#include "core/manager/shapes.hpp"
#include "core/results/reader.hpp"
#include "python/bindings/bindings.hpp"

namespace nb = nanobind;
using namespace nb::literals;
using namespace matrix;

namespace {

[[noreturn]] void raise_error(const Problem& problem) {
    const nb::object kind = nb::module_::import_("matrix.errors").attr("MatrixError");
    PyErr_SetObject(kind.ptr(), kind(problem.code, problem.text, problem.fix).ptr());
    throw nb::python_error();
}

/// One row for each point or element. Numbers that stand alone give a list, not a table.
nb::object as_numpy(std::vector<double> values, std::size_t width) {
    auto* kept = new std::vector<double>(std::move(values));
    const nb::capsule owner(kept,
                            [](void* data) noexcept { delete static_cast<std::vector<double>*>(data); });
    const std::size_t shape[2]{kept->size() / width, width};
    return nb::cast(nb::ndarray<nb::numpy, double>(kept->data(), width == 1 ? 1 : 2, shape, owner));
}

nb::object as_numpy(const std::vector<results::Point>& points) {
    std::vector<double> values;
    for (const auto& point : points) values.insert(values.end(), point.begin(), point.end());
    return as_numpy(std::move(values), 3);
}

}  // namespace

void bind_tools(nb::module_& m) {
    nb::class_<results::Run>(m, "RunFile", "The numbers of a finished run, or of one .vtu file of ours")
        .def_static(
            "open",
            [](const std::filesystem::path& path) {
                auto run = results::Run::open(path);
                if (!run) raise_error(run.problem());
                return std::move(run.value());
            },
            "path"_a)
        .def_prop_ro("id", &results::Run::id)
        .def_prop_ro("folder", &results::Run::folder)
        .def_prop_ro("units",
                     [](const results::Run& run) {
                         nb::dict units;
                         for (const auto& info : run.fields()) units[info.name.c_str()] = info.unit;
                         return units;
                     })
        .def(
            "field",
            [](const results::Run& run, const std::string& name) {
                auto field = run.field(name);
                if (!field) raise_error(field.problem());
                return as_numpy(std::move(field.value().values), field.value().info.width);
            },
            "name"_a)
        .def(
            "places", [](const results::Run& run, bool of_points) { return as_numpy(run.places(of_points)); },
            "of_points"_a, "Of the points, or the centres of the elements, before anything moved");
    m.def("shape_sets", [] {
        nb::dict sets;
        for (const auto& [name, does, get] : manager::shape_sets())
            sets[name.c_str()] = nb::make_tuple(does, get);
        return sets;
    });
    m.def("anatomy_folder", &manager::anatomy_folder,
          "$MATRIX_ANATOMY, or .anatomy in this folder or one above it");
}
