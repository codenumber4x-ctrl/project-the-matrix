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
#include <future>
#include <memory>

#include "adapters/commands/file_commands.hpp"
#include "adapters/contract/tools.hpp"
#include "adapters/febio/febio.hpp"
#include "adapters/febio/raw.hpp"
#include "core/geometry/import/surface.hpp"
#include "core/geometry/mesh/fibres.hpp"
#include "core/geometry/mesh/select.hpp"
#include "core/geometry/mesh/strain.hpp"
#include "core/geometry/single_file.hpp"
#include "python/bindings/bindings.hpp"

namespace nb = nanobind;
using namespace nb::literals;
using namespace matrix;
using geometry::Mesh;
using geometry::Point;
using geometry::Surface;
using Path = std::filesystem::path;

namespace {

[[noreturn]] void raise_error(const Problem& problem) {
    const nb::object kind = nb::module_::import_("matrix.errors").attr("MatrixError");
    PyErr_SetObject(kind.ptr(), kind(problem.code, problem.text, problem.fix).ptr());
    throw nb::python_error();
}

template <class T>
T value_or_raise(Outcome<T> outcome) {
    if (!outcome) raise_error(outcome.problem());
    return std::move(outcome.value());
}

/// Runs work that may take long. Other Python threads go on, and Ctrl+C ends the outside programs.
template <class Work>
auto wait_for(Work work) {
    auto answer = std::async(std::launch::async, std::move(work));
    while (true) {
        {
            const nb::gil_scoped_release others_may_run;
            if (answer.wait_for(std::chrono::milliseconds(100)) == std::future_status::ready) break;
        }
        if (PyErr_CheckSignals() != 0) {
            {
                // Again and again, because the work may still be about to start a program.
                const nb::gil_scoped_release others_may_run;
                do {
                    engine::end_programs();
                } while (answer.wait_for(std::chrono::milliseconds(100)) != std::future_status::ready);
            }
            throw nb::python_error();
        }
    }
    return answer.get();
}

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
using Numbers = nb::ndarray<const std::int32_t, nb::ndim<1>, nb::c_contig, nb::device::cpu>;
using AnyValues = nb::ndarray<const double, nb::c_contig, nb::device::cpu>;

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

std::vector<std::int32_t> numbers_from(const Numbers& array) {
    return {array.data(), array.data() + array.shape(0)};
}

/// A table that shares memory with its C++ owner, read only.
template <class T, std::size_t Width, class Owner, class Row>
nb::object shared_rows(const Owner& owner, const std::vector<Row>& rows) {
    static_assert(sizeof(Row) == Width * sizeof(T));
    const T* start = rows.empty() ? nullptr : rows.front().data();
    return nb::cast(
        nb::ndarray<nb::numpy, const T, nb::ndim<2>>(start, {rows.size(), Width}, nb::find(owner)));
}

/// Hands a list over to numpy, without copying.
template <class T>
nb::object given_away(std::vector<T> list) {
    auto kept = std::make_unique<std::vector<T>>(std::move(list));
    T* start = kept->data();
    const std::size_t count = kept->size();
    const nb::capsule owner(kept.release(), [](void* list_again) noexcept {
        const std::unique_ptr<std::vector<T>> ends_here(static_cast<std::vector<T>*>(list_again));
    });
    return nb::cast(nb::ndarray<nb::numpy, T, nb::ndim<1>>(start, {count}, owner));
}

template <std::size_t Width, class Row>
nb::object given_away_rows(const std::vector<Row>& rows) {
    std::vector<double> flat;
    flat.reserve(Width * rows.size());
    for (const auto& row : rows) flat.insert(flat.end(), row.begin(), row.end());
    return given_away(std::move(flat)).attr("reshape")(rows.size(), Width);
}

void bind_files(nb::module_& m) {
    m.def(
        "parse_quantity",
        [](const std::string& text, const std::string& kind) {
            return value_or_raise(units::parse_quantity(text, dimension_named(kind))).si;
        },
        "text"_a, "kind"_a, "\"8 mm\" of kind length gives 0.008. Always SI.");
    m.def(
        "find_tool",
        [](const std::string& tool, const std::string& program) {
            return value_or_raise(engine::find_tool(tool, program));
        },
        "tool"_a, "program"_a);
    m.def(
        "write_safely",
        [](const Path& path, const std::string& text) { value_or_raise(files::write_safely(path, text)); },
        "path"_a, "text"_a);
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
    m.def(
        "write_msh",
        [](const Path& path, const Mesh& mesh) { value_or_raise(geometry::write_msh(path, mesh)); }, "path"_a,
        "mesh"_a);
    m.def(
        "write_vtu",
        [](const Path& path, const Mesh& mesh,
           const std::vector<std::tuple<std::string, bool, AnyValues>>& fields) {
            std::vector<geometry::Field> list;
            for (const auto& [name, on_points, values] : fields) {
                const std::size_t width = values.ndim() == 2 ? values.shape(1) : 1;
                list.push_back({name, on_points, width, {values.data(), values.data() + values.size()}});
            }
            value_or_raise(geometry::write_vtu(path, mesh, list));
        },
        "path"_a, "mesh"_a, "fields"_a, "Fields are (name with unit, on points or on elements, array)");
    m.def("find_problems", &geometry::find_problems, "surface"_a);
    m.def(
        "problems_of",
        [](const geometry::SurfaceReport& report) { return problems_from(geometry::problems_of(report)); },
        "report"_a, "The same as (code, text, what to do)");
    m.def("check_quality", &geometry::check_quality, "mesh"_a);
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
        "principal_strains",
        [](const Mesh& mesh, const Rows<double, 3>& move_m) {
            return given_away_rows<2>(geometry::principal_strains(mesh, rows_from<Point>(move_m)));
        },
        "mesh"_a, "move_m"_a, "Smallest and largest strain of each element");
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
    m.def(
        "select_along",
        [](const Rows<double, 3>& points, const std::array<double, 3>& direction, double from, double to) {
            return given_away(geometry::select_along(rows_from<Point>(points), Point{direction}, from, to));
        },
        "points"_a, "direction"_a, "from_share"_a, "to_share"_a);
    m.def(
        "make_fibres",
        [](const Mesh& mesh, const Numbers& start, const Numbers& end) {
            const auto first = numbers_from(start), last = numbers_from(end);
            const auto fibres =
                value_or_raise(wait_for([&] { return geometry::make_fibres(mesh, first, last); }));
            return given_away_rows<3>(fibres);
        },
        "mesh"_a, "start"_a, "end"_a);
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

void bind_febio(nb::module_ m) {
    using febio::Material;
    using febio::Results;
    nb::class_<Material>(m, "Material")
        .def(nb::init<>())
        .def_rw("youngs_modulus_Pa", &Material::youngs_modulus_Pa)
        .def_rw("poisson_ratio", &Material::poisson_ratio)
        .def_rw("density_kg_m3", &Material::density_kg_m3)
        .def_rw("active_stress_Pa", &Material::active_stress_Pa)
        .def_rw("activation", &Material::activation)
        .def_rw("force_length_width", &Material::force_length_width);
    nb::class_<Results>(m, "Results")
        .def_prop_ro("move_m", [](const Results& r) { return shared_rows<double, 3>(r, r.move_m); })
        .def_prop_ro("reaction_N", [](const Results& r) { return shared_rows<double, 3>(r, r.reaction_N); })
        .def_prop_ro(
            "stress_Pa", [](const Results& r) { return shared_rows<double, 6>(r, r.stress_Pa); },
            "Cauchy stress: xx yy zz xy yz xz")
        .def_prop_ro("volume_ratio", [](const Results& r) { return given_away(r.volume_ratio); })
        .def_ro("rounding_N", &Results::rounding_N)
        .def_ro("seconds", &Results::seconds);
    m.def(
        "check_room",
        [](const Path& shape, const std::string& units, double size_m, const Path& mesh, const Path& folder) {
            validation::Study study;
            study.shape = shape;
            study.units = units;
            study.size_m = size_m;
            study.mesh_file = mesh;
            if (const auto problem = febio::check_room(study, folder)) raise_error(*problem);
        },
        "shape"_a, "units"_a, "size_m"_a, "mesh"_a, "folder"_a,
        "Raises E-MEMORY or E-DISK if a run of this size does not fit");
    m.def(
        "solve",
        [](const Mesh& mesh, const Material& material, const std::optional<Rows<double, 3>>& fibres,
           const std::vector<std::pair<Numbers, std::array<double, 3>>>& moves,
           const std::vector<std::pair<Numbers, std::array<double, 3>>>& loads, int steps, const Path& folder,
           double limit_s, int threads, const std::string& raw, const std::string& settings) {
            febio::Model model{.mesh = mesh, .fibres = {}, .material = material, .moves = {}, .loads = {}};
            model.steps = steps;
            model.raw = Json::parse(raw);
            model.settings = Json::parse(settings);
            if (fibres) model.fibres = rows_from<Point>(*fibres);
            for (const auto& [points, distance] : moves) {
                model.moves.push_back(
                    {numbers_from(points), std::vector<Point>(points.shape(0), Point{distance})});
            }
            for (const auto& [points, force] : loads) {
                model.loads.push_back({numbers_from(points), Point{force}});
            }
            return value_or_raise(
                wait_for([&] { return febio::solve(model, folder, engine::Seconds(limit_s), threads); }));
        },
        "mesh"_a, "material"_a, "fibres"_a.none(), "moves"_a, "loads"_a, "steps"_a, "folder"_a, "limit_s"_a,
        "threads"_a, "raw"_a = "null", "settings"_a = "null",
        "Moves are (points, distance in m), loads are (points, force in N shared by them). raw and settings "
        "are "
        "JSON: parts in FEBio's own words, and changed settings of the project");
    m.def(
        "settings_of",
        [](const Path& project) {
            const auto all = value_or_raise(adapters::read_tool_settings(project));
            return all.value("febio", Json::object()).dump();
        },
        "project"_a, "Settings of FEBio that this project changed, as JSON");
    m.def(
        "check_raw",
        [](const std::string& raw) {
            if (const auto wrong = febio::check_raw(Json::parse(raw))) raise_error(*wrong);
        },
        "raw"_a, "Refuses names that FEBio does not know");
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
    bind_febio(m.def_submodule("febio", "The FEBio adapter"));
    bind_session(m);
    bind_studies(m);
    bind_tools(m);
}
