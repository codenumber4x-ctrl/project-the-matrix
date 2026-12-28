// Makes the C++ parts usable from Python. Arrays go in and out as numpy, problems become MatrixError.
#include <nanobind/nanobind.h>
#include <nanobind/ndarray.h>
#include <nanobind/stl/array.h>
#include <nanobind/stl/filesystem.h>
#include <nanobind/stl/map.h>
#include <nanobind/stl/optional.h>
#include <nanobind/stl/pair.h>
#include <nanobind/stl/string.h>
#include <nanobind/stl/tuple.h>
#include <nanobind/stl/vector.h>

#include <algorithm>

#include "adapters/commands/file_commands.hpp"
#include "core/geometry/import/surface.hpp"
#include "core/geometry/mesh/select.hpp"
#include "core/geometry/single_file.hpp"
#include "python/bindings/bindings.hpp"
#include "python/bindings/convert.hpp"

namespace nb = nanobind;
using namespace nb::literals;
using namespace matrix;
using namespace matrix::python;
using geometry::Mesh;
using geometry::Point;
using geometry::Surface;
using Path = std::filesystem::path;

namespace {

std::optional<units::Unit> unit_from(const std::optional<std::string>& text) {
    if (!text) return std::nullopt;
    return value_or_raise(units::parse_unit(*text));
}

const units::Dimension& dimension_named(const std::string& name) {
    static const std::pair<std::string_view, units::Dimension> known[] = {
        {"number", units::kNone}, {"length", units::kLength},     {"time", units::kTime},
        {"force", units::kForce}, {"pressure", units::kPressure}, {"density", units::kDensity}};
    const auto* found = std::ranges::find(known, name, &std::pair<std::string_view, units::Dimension>::first);
    if (found == std::end(known)) throw nb::value_error("unknown kind of quantity");
    return found->second;
}

template <class T, nb::ssize_t Width>
using Rows = nb::ndarray<const T, nb::shape<-1, Width>, nb::c_contig, nb::device::cpu>;

template <class Row, class T, nb::ssize_t Width>
std::vector<Row> rows_from(const Rows<T, Width>& array) {
    std::vector<Row> rows(array.shape(0));
    const T* next = array.data();
    for (auto& row : rows) {
        for (auto& value : row) value = *next++;
    }
    return rows;
}

using Problems = std::vector<std::array<std::string, 3>>;
Problems problems_from(const std::vector<Problem>& problems) {
    Problems list;
    for (const auto& p : problems) list.push_back({p.code, p.text, p.fix});
    return list;
}

/// A table that shares memory with its C++ owner, read only.
template <class T, std::size_t Width, class Owner, class Row>
nb::object shared_rows(const Owner& owner, const std::vector<Row>& rows) {
    static_assert(sizeof(Row) == Width * sizeof(T));
    const T* start = rows.empty() ? nullptr : rows.front().data();
    return nb::cast(
        nb::ndarray<nb::numpy, const T, nb::ndim<2>>(start, {rows.size(), Width}, nb::find(owner)));
}

void bind_files(nb::module_& m) {
    m.def(
        "parse_quantity",
        [](const std::string& text, const std::string& kind) {
            return value_or_raise(units::parse_quantity(text, dimension_named(kind))).si;
        },
        "text"_a, "kind"_a, "\"8 mm\" of kind length gives 0.008. Always SI.");
}

void bind_shapes(nb::module_& m) {
    nb::class_<Surface>(m, "Surface", "A skin of triangles, in metres")
        .def("__init__",
             [](Surface* self, const Rows<double, 3>& points, const Rows<std::int32_t, 3>& triangles) {
                 std::construct_at(self, rows_from<Point>(points), rows_from<geometry::Triangle>(triangles));
             })
        .def_prop_ro("points", [](const Surface& s) { return shared_rows<double, 3>(s, s.points); })
        .def_prop_ro("triangles",
                     [](const Surface& s) { return shared_rows<std::int32_t, 3>(s, s.triangles); });
    nb::class_<Mesh>(m, "Mesh", "A solid of four-sided elements, in metres")
        .def("__init__",
             [](Mesh* self, const Rows<double, 3>& points, const Rows<std::int32_t, 4>& tets) {
                 std::construct_at(self, rows_from<Point>(points), rows_from<geometry::Tet>(tets));
             })
        .def_prop_ro("points", [](const Mesh& s) { return shared_rows<double, 3>(s, s.points); })
        .def_prop_ro("tets", [](const Mesh& s) { return shared_rows<std::int32_t, 4>(s, s.tets); });
}

void bind_reports(nb::module_& m) {
    nb::class_<geometry::SurfaceReport>(m, "SurfaceReport")
        .def_ro("open_edges", &geometry::SurfaceReport::open_edges)
        .def_ro("crowded_edges", &geometry::SurfaceReport::crowded_edges)
        .def_ro("flipped_edges", &geometry::SurfaceReport::flipped_edges)
        .def_ro("flat_triangles", &geometry::SurfaceReport::flat_triangles)
        .def_ro("pieces", &geometry::SurfaceReport::pieces)
        .def_ro("volume_m3", &geometry::SurfaceReport::volume_m3)
        .def_ro("area_m2", &geometry::SurfaceReport::area_m2)
        .def_prop_ro("low", [](const geometry::SurfaceReport& r) { return std::array<double, 3>(r.low); })
        .def_prop_ro("high", [](const geometry::SurfaceReport& r) { return std::array<double, 3>(r.high); })
        .def_prop_ro("closed", &geometry::SurfaceReport::closed);
    nb::class_<geometry::Quality>(m, "Quality")
        .def_ro("inverted", &geometry::Quality::inverted)
        .def_ro("worst_shape", &geometry::Quality::worst_shape)
        .def_ro("worst", &geometry::Quality::worst)
        .def_ro("volume_m3", &geometry::Quality::volume_m3);
    nb::class_<geometry::Change>(m, "Change")
        .def_ro("largest_move_m", &geometry::Change::largest_move_m)
        .def_ro("volume_change", &geometry::Change::volume_change);
}

void bind_geometry(nb::module_& m) {
    m.def(
        "read_surface",
        [](const Path& path, const std::optional<std::string>& unit) {
            return value_or_raise(geometry::read_surface(path, unit_from(unit)));
        },
        "path"_a, "unit"_a);
    m.def(
        "read_mesh",
        [](const Path& path, const std::optional<std::string>& unit) {
            return value_or_raise(geometry::read_mesh(path, unit_from(unit)));
        },
        "path"_a, "unit"_a = nb::none());
    m.def("surface_of", &geometry::surface_of, "mesh"_a);
    m.def(
        "volumes_of",
        [](const Mesh& mesh) {
            std::vector<double> volumes_m3(mesh.tets.size());
            for (std::size_t i = 0; i < volumes_m3.size(); ++i) volumes_m3[i] = geometry::volume_of(mesh, i);
            return given_away(std::move(volumes_m3));
        },
        "mesh"_a, "Volume of each element");
    m.def(
        "measure_change",
        [](const Surface& before, const Surface& after) {
            return wait_for([&] { return geometry::measure_change(before, after); });
        },
        "before"_a, "after"_a);
    m.def(
        "long_axis",
        [](const Rows<double, 3>& points) {
            return std::array<double, 3>(geometry::long_axis(rows_from<Point>(points)));
        },
        "points"_a);
}

void bind_single_files(nb::module_& m) {
    nb::class_<geometry::FileCheck>(m, "FileCheck")
        .def_ro("is_mesh", &geometry::FileCheck::is_mesh)
        .def_ro("points", &geometry::FileCheck::points)
        .def_ro("triangles", &geometry::FileCheck::triangles)
        .def_ro("elements", &geometry::FileCheck::elements)
        .def_ro("format", &geometry::FileCheck::format)
        .def_ro("bodies", &geometry::FileCheck::bodies)
        .def_ro("regions", &geometry::FileCheck::regions)
        .def_prop_ro("warnings",
                     [](const geometry::FileCheck& check) { return problems_from(check.warnings); })
        .def_ro("surface", &geometry::FileCheck::surface)
        .def_ro("quality", &geometry::FileCheck::quality)
        .def_prop_ro("problems",
                     [](const geometry::FileCheck& check) { return problems_from(check.problems); });
    nb::class_<geometry::MeshedFile>(m, "MeshedFile")
        .def_ro("mesh", &geometry::MeshedFile::mesh)
        .def_prop_ro("size_m", [](const geometry::MeshedFile& f) { return f.used.size_m; })
        .def_prop_ro("max_change_m", [](const geometry::MeshedFile& f) { return f.used.max_change_m; })
        .def_ro("quality", &geometry::MeshedFile::quality)
        .def_ro("before", &geometry::MeshedFile::before)
        .def_prop_ro("before_problems",
                     [](const geometry::MeshedFile& f) { return problems_from(f.before_problems); })
        .def_ro("change", &geometry::MeshedFile::change)
        .def_prop_ro("warnings",
                     [](const geometry::MeshedFile& f) { return problems_from(geometry::warnings_of(f)); })
        .def_ro("tries", &geometry::MeshedFile::tries);
    m.def(
        "check_file",
        [](const Path& source, const std::optional<std::string>& unit) {
            return value_or_raise(geometry::check_file(source, unit_from(unit)));
        },
        "source"_a, "unit"_a);
    m.def(
        "mesh_file",
        [](const Path& source, const Path& target, const std::optional<std::string>& unit, double size_m,
           double max_change_m, int threads, double limit_s, const std::string& mesher,
           const std::map<std::string, std::string>& own) {
            const auto known_unit = unit_from(unit);
            const auto tool = value_or_raise(geometry::find_mesher(mesher));
            const geometry::MeshOptions options{.size_m = size_m,
                                                .max_change_m = max_change_m,
                                                .cores = threads,
                                                .limit_s = limit_s,
                                                .own = own};
            return value_or_raise(wait_for(
                [&] { return geometry::mesh_file(source, target, known_unit, options, tool.mesh); }));
        },
        "source"_a, "target"_a, "unit"_a, "size_m"_a = 0.0, "max_change_m"_a = 0.0, "threads"_a = 1,
        "limit_s"_a = 600.0, "mesher"_a = "", "options"_a = std::map<std::string, std::string>(),
        "A size of 0 is chosen from the shape, and an empty mesher is the first one");
    m.def(
        "file_command",
        [](const std::string& name, const std::string& inputs) {
            const auto values = Json::parse(inputs);
            const auto result = value_or_raise(wait_for([&] {
                return name == "RepairFile" ? commands::repair_file(values) : commands::convert_file(values);
            }));
            Json warnings = Json::array();
            for (const auto& w : result.warnings) warnings.push_back({w.code, w.text, w.fix});
            return Json{{"value", result.value}, {"warnings", warnings}}.dump();
        },
        "name"_a, "inputs"_a, "RepairFile or ConvertFile, as JSON in and out");
}

}  // namespace

NB_MODULE(_core, m) {
    m.doc() = "C++ parts of The Matrix. All values are in SI units. Use the functions of matrix instead";
    m.attr("__version__") = MATRIX_VERSION;
    commands::add_file_tools();
    bind_files(m);
    bind_shapes(m);
    bind_reports(m);
    bind_geometry(m);
    bind_single_files(m);
    bind_session(m);
    bind_studies(m);
    bind_tools(m);
}
