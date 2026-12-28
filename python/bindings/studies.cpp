// Study files and the engine for Python.
#include <nanobind/stl/filesystem.h>
#include <nanobind/stl/function.h>
#include <nanobind/stl/optional.h>
#include <nanobind/stl/string.h>

#include <atomic>
#include <exception>

#include "core/links/engine_client.hpp"
#include "core/validation/schema.hpp"
#include "engine/study/check.hpp"
#include "python/bindings/bindings.hpp"

namespace nb = nanobind;
using namespace nb::literals;
using namespace matrix;
using Path = std::filesystem::path;
using MaybePath = std::optional<Path>;

namespace {

nb::object as_python(const Json& value) {
    return nb::module_::import_("json").attr("loads")(
        value.dump(-1, ' ', false, Json::error_handler_t::replace));
}

template <class T>
T value_or_raise(Outcome<T> outcome) {
    if (outcome) return std::move(outcome.value());
    const auto& problem = outcome.problem();
    const nb::object kind = nb::module_::import_("matrix.errors").attr("MatrixError");
    PyErr_SetObject(kind.ptr(), kind(problem.code, problem.text, problem.fix).ptr());
    throw nb::python_error();
}

/// Items are the text of a list, as items_as_json writes it.
validation::Surroundings project_from(const MaybePath& folder, const std::string& items) {
    return {folder.value_or(Path()), validation::items_from_json(Json::parse(items))};
}

nb::object as_python(const links::RunState& run) {
    return as_python(Json{{"folder", run.folder.string()},
                          {"study", run.study},
                          {"state", run.state},
                          {"code", run.error.code},
                          {"text", run.error.text},
                          {"fix", run.error.fix}});
}

/// Other Python threads go on while the engine works.
template <class Work>
auto wait_for(Work work) {
    const nb::gil_scoped_release others_may_run;
    return work();
}

using Tell = std::function<void(const std::string&, double, const std::string&)>;

/// The telling happens in this thread, so an exception of Python, also Ctrl+C, ends the watching.
nb::object watch_run(const Path& folder, const Tell& tell) {
    std::atomic<bool> leave = false;
    std::exception_ptr thrown;
    auto run = wait_for([&] {
        return links::watch_run(
            folder,
            [&](const links::RunProgress& now) {
                const nb::gil_scoped_acquire python;
                try {
                    if (!leave) tell(now.step, now.share, now.text);
                    if (PyErr_CheckSignals() != 0) throw nb::python_error();
                } catch (...) {
                    thrown = std::current_exception();
                    leave = true;
                }
            },
            leave);
    });
    if (thrown) std::rethrow_exception(thrown);
    return as_python(value_or_raise(std::move(run)));
}

void bind_engine(nb::module_ m) {
    m.def(
        "start_run",
        [](const Path& study, const Path& folder, int cores, bool allow_holes, const MaybePath& mesh,
           const MaybePath& project, const std::string& items) {
            const links::StudyOrder order{study, folder,      project_from(project, items),
                                          cores, allow_holes, mesh.value_or(Path())};
            return as_python(value_or_raise(wait_for([&] { return links::start_run(order); })));
        },
        "study"_a, "folder"_a, "cores"_a = 0, "allow_holes"_a = false, "mesh"_a = nb::none(),
        "project"_a = nb::none(), "items"_a = "[]",
        "Starts, or lets the run wait for others. It goes on when this program ends");
    m.def("watch_run", &watch_run, "folder"_a, "tell"_a, "tell(step, share, text), until the run is over");
    m.def(
        "stop_run",
        [](const Path& folder) {
            return as_python(value_or_raise(wait_for([&] { return links::stop_run(folder); })));
        },
        "folder"_a);
    m.def(
        "read_run", [](const Path& folder) { return as_python(value_or_raise(links::read_run(folder))); },
        "folder"_a);
    m.def("list_runs", [] {
        nb::list runs;
        for (const auto& run : value_or_raise(wait_for([] { return links::list_runs(); }))) {
            runs.append(as_python(run));
        }
        return runs;
    });
    m.def(
        "check_study",
        [](const Path& study) {
            Json list = Json::array();
            for (const auto& one :
                 value_or_raise(wait_for([&] { return links::check_study({.study = study}); }))) {
                list.push_back(as_json(one));
            }
            return as_python(list);
        },
        "study"_a);
}

}  // namespace

void bind_studies(nb::module_& m) {
    bind_engine(m.def_submodule("engine", "Runs in a process of their own"));
    m.def(
        "read_study",
        [](const Path& file, const MaybePath& project, const std::string& items) {
            return as_python(
                as_json(value_or_raise(validation::read_study(file, project_from(project, items)))));
        },
        "file"_a, "project"_a = nb::none(), "items"_a = "[]",
        "The study in SI units, its problems, and what it leaves out");
    m.def(
        "check_study",
        [](const Path& file, const MaybePath& project, const std::string& items) {
            const auto surroundings = project_from(project, items);
            auto found = wait_for([&] { return engine::check_study(file, surroundings); });
            Json list = Json::array();
            for (const auto& problem : value_or_raise(std::move(found))) list.push_back(as_json(problem));
            return as_python(list);
        },
        "file"_a, "project"_a = nb::none(), "items"_a = "[]");
    m.def(
        "make_schema",
        [](const std::string& kind) { return as_python(value_or_raise(validation::make_schema(kind))); },
        "kind"_a, "All fields of a kind of file, such as study");
}
