// What the Python scripts for tools and results need beside the commands: whole fields as numpy arrays.
#include <nanobind/nanobind.h>
#include <nanobind/stl/filesystem.h>
#include <nanobind/stl/string.h>
#include <nanobind/stl/vector.h>

#include "core/results/reader.hpp"
#include "python/bindings/bindings.hpp"
#include "python/bindings/convert.hpp"

namespace nb = nanobind;
using namespace nb::literals;
using namespace matrix;
using namespace matrix::python;

namespace {

/// One row for each point or element. Numbers that stand alone give a list, not a table.
nb::object as_numpy(std::vector<double> values, std::size_t width) {
    const std::size_t count = values.size() / width;
    const auto list = given_away(std::move(values));
    return width == 1 ? list : list.attr("reshape")(count, width);
}

nb::object as_numpy(const std::vector<results::Point>& points) { return given_away_rows<3>(points); }

}  // namespace

void bind_tools(nb::module_& m) {
    nb::class_<results::Run>(m, "RunFile", "The numbers of a finished run, or of one .vtu file of ours")
        .def_static(
            "open",
            [](const std::filesystem::path& path) { return value_or_raise(results::Run::open(path)); },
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
                auto field = value_or_raise(run.field(name));
                return as_numpy(std::move(field.values), field.info.width);
            },
            "name"_a)
        .def(
            "places", [](const results::Run& run, bool of_points) { return as_numpy(run.places(of_points)); },
            "of_points"_a, "Of the points, or the centres of the elements, before anything moved");
}
