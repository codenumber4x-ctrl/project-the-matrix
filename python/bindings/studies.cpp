// Study files and the engine for Python.
#include <nanobind/stl/filesystem.h>
#include <nanobind/stl/function.h>
#include <nanobind/stl/optional.h>
#include <nanobind/stl/string.h>

#include <atomic>
#include <exception>
#include <mutex>

#include "core/links/engine_client.hpp"
#include "core/validation/schema.hpp"
#include "engine/study/check.hpp"
#include "engine/study/study.hpp"
#include "python/bindings/bindings.hpp"
#include "python/bindings/convert.hpp"

namespace nb = nanobind;
using namespace nb::literals;
using namespace matrix;
using namespace matrix::python;
using Path = std::filesystem::path;
using MaybePath = std::optional<Path>;

namespace {

nb::object as_python(const Json& value) {
    return nb::module_::import_("json").attr("loads")(
        value.dump(-1, ' ', false, Json::error_handler_t::replace));
}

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

nb::tuple problems_of(const std::vector<validation::Mistake>& mistakes) {
    const nb::object kind = nb::module_::import_("matrix.errors").attr("Problem");
    nb::list list;
    for (const auto& one : mistakes) {
        list.append(kind(one.code, one.text, one.fix, one.line > 0 ? nb::cast(one.line) : nb::none(),
                         one.field, one.stops ? "stop" : "warn"));
    }
    return nb::tuple(list);
}

/// Texts of a run, on their way from its thread to that of Python.
class Texts {
  public:
    void add(const std::string& text) {
        const std::scoped_lock lock(alone_);
        list_.push_back(text);
    }
    void pass_on(const nb::callable& say) {
        for (const auto& text : take()) say(text);
    }

  private:
    std::vector<std::string> take() {
        const std::scoped_lock lock(alone_);
        return std::exchange(list_, {});
    }
    std::mutex alone_;
    std::vector<std::string> list_;
};

nb::dict as_python(engine::FinishedRun run) {
    nb::dict fields;
    fields["folder"] = nb::cast(run.folder);
    fields["summary"] = as_python(run.summary);
    fields["mesh"] = nb::cast(std::move(run.mesh));
    fields["move_m"] = given_away_rows<3>(run.solved.move_m);
    fields["reaction_N"] = given_away_rows<3>(run.solved.reaction_N);
    fields["stress_Pa"] = given_away_rows<6>(run.solved.stress_Pa);
    fields["von_mises_Pa"] = given_away(std::move(run.von_mises_Pa));
    fields["volume_ratio"] = given_away(std::move(run.solved.volume_ratio));
    fields["fibres"] = run.fibres.empty() ? nb::none() : given_away_rows<3>(run.fibres);
    fields["rounding_N"] = run.solved.rounding_N;
    return fields;
}

nb::dict run_study(const Path& study, const MaybePath& folder, int cores, const MaybePath& mesh,
                   bool allow_holes, const nb::callable& say) {
    const links::StudyOrder order{.study = study,
                                  .folder = folder.value_or(Path()),
                                  .cores = cores,
                                  .allow_holes = allow_holes,
                                  .mesh = mesh.value_or(Path())};
    std::vector<validation::Mistake> mistakes;
    std::atomic<bool> stop = false;
    Texts texts;
    const auto tell = [&](const std::string&, double, const std::string& text) { texts.add(text); };
    auto run = wait_for(
        [&]() -> Outcome<engine::FinishedRun> {
            auto prepared = engine::prepare(order, mistakes);
            if (!prepared) return prepared.problem();
            return engine::run_study(std::move(prepared.value()), tell, stop);
        },
        [&] { texts.pass_on(say); }, [&] { stop = true; });
    if (!run) raise_error(run.problem(), problems_of(mistakes));
    return as_python(std::move(run.value()));
}

/// Other Python threads go on while the engine works.
template <class Work>
auto without_python(Work work) {
    const nb::gil_scoped_release others_may_run;
    return work();
}

using Tell = std::function<void(const std::string&, double, const std::string&)>;

/// The telling happens in this thread, so an exception of Python, also Ctrl+C, ends the watching.
nb::object watch_run(const Path& folder, const Tell& tell) {
    std::atomic<bool> leave = false;
    std::exception_ptr thrown;
    auto run = without_python([&] {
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
            return as_python(value_or_raise(without_python([&] { return links::start_run(order); })));
        },
        "study"_a, "folder"_a, "cores"_a = 0, "allow_holes"_a = false, "mesh"_a = nb::none(),
        "project"_a = nb::none(), "items"_a = "[]",
        "Starts, or lets the run wait for others. It goes on when this program ends");
    m.def("watch_run", &watch_run, "folder"_a, "tell"_a, "tell(step, share, text), until the run is over");
    m.def(
        "stop_run",
        [](const Path& folder) {
            return as_python(value_or_raise(without_python([&] { return links::stop_run(folder); })));
        },
        "folder"_a);
    m.def(
        "read_run", [](const Path& folder) { return as_python(value_or_raise(links::read_run(folder))); },
        "folder"_a);
    m.def("list_runs", [] {
        nb::list runs;
        for (const auto& run : value_or_raise(without_python([] { return links::list_runs(); }))) {
            runs.append(as_python(run));
        }
        return runs;
    });
    m.def(
        "check_study",
        [](const Path& study) {
            Json list = Json::array();
            for (const auto& one :
                 value_or_raise(without_python([&] { return links::check_study({.study = study}); }))) {
                list.push_back(validation::as_json(one));
            }
            return as_python(list);
        },
        "study"_a);
}

}  // namespace

void bind_studies(nb::module_& m) {
    bind_engine(m.def_submodule("engine", "Runs in a process of their own"));
    m.def("run_study", &run_study, "study"_a, "folder"_a, "cores"_a, "mesh"_a, "allow_holes"_a, "say"_a,
          "Runs a study inside this program and waits. say gets a text at each step. Cores of 0, and None, "
          "stand for what the study says");
    m.def(
        "check_study",
        [](const Path& file) {
            return problems_of(value_or_raise(without_python([&] { return engine::check_all(file); })));
        },
        "file"_a);
    m.def(
        "cores_of_study",
        [](const Path& file) { return value_or_raise(validation::read_study(file)).study.cores; }, "file"_a,
        "The cores that a run of this file gets: its own number, or else that of the user");
    m.def(
        "make_schema",
        [](const std::string& kind) { return as_python(value_or_raise(validation::make_schema(kind))); },
        "kind"_a, "All fields of a kind of file, such as study");
}
