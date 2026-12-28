// Makes the open project usable from Python. Plain dictionaries and lists go in and out, and problems become
// MatrixError.
#include "core/commands/session.hpp"

#include <nanobind/nanobind.h>
#include <nanobind/stl/filesystem.h>
#include <nanobind/stl/optional.h>
#include <nanobind/stl/pair.h>
#include <nanobind/stl/string.h>
#include <nanobind/stl/vector.h>

#include <chrono>
#include <future>
#include <memory>
#include <optional>

#include "adapters/commands/all_commands.hpp"
#include "core/project/project_io.hpp"
#include "core/security/trust.hpp"
#include "python/bindings/bindings.hpp"

namespace nb = nanobind;
using namespace nb::literals;
using namespace matrix;

namespace {

nb::object python_problem(const Problem& problem) {
    return nb::module_::import_("matrix.errors").attr("Problem")(problem.code, problem.text, problem.fix);
}

nb::list python_problems(const std::vector<Problem>& problems) {
    nb::list list;
    for (const auto& problem : problems) list.append(python_problem(problem));
    return list;
}

template <class T>
T value_or_raise(Outcome<T> outcome) {
    if (outcome) return std::move(outcome.value());
    const auto& [code, text, fix] = outcome.problem();
    const nb::object kind = nb::module_::import_("matrix.errors").attr("MatrixError");
    PyErr_SetObject(kind.ptr(), kind(code, text, fix).ptr());
    throw nb::python_error();
}

nb::object to_python(const Json& value) {
    switch (value.type()) {
        case Json::value_t::boolean:
            return nb::bool_(value.get<bool>());
        case Json::value_t::number_integer:
            return nb::int_(value.get<std::int64_t>());
        case Json::value_t::number_unsigned:
            return nb::int_(value.get<std::uint64_t>());
        case Json::value_t::number_float:
            return nb::float_(value.get<double>());
        case Json::value_t::string:
            return nb::str(value.get_ref<const std::string&>().c_str(),
                           value.get_ref<const std::string&>().size());
        case Json::value_t::array: {
            nb::list list;
            for (const auto& entry : value) list.append(to_python(entry));
            return list;
        }
        case Json::value_t::object: {
            nb::dict fields;
            for (const auto& [name, entry] : value.items())
                fields[nb::str(name.c_str(), name.size())] = to_python(entry);
            return fields;
        }
        default:
            return nb::none();
    }
}

Json from_python(nb::handle value) {
    if (value.is_none()) return nullptr;
    if (nb::isinstance<nb::bool_>(value)) return nb::cast<bool>(value);
    if (nb::isinstance<nb::str>(value)) return nb::cast<std::string>(value);
    if (nb::isinstance<nb::float_>(value)) return nb::cast<double>(value);
    if (PyIndex_Check(value.ptr()) != 0)
        return nb::cast<std::int64_t>(nb::int_(value));  // also numpy's numbers
    if (nb::hasattr(value, "__fspath__")) return nb::cast<std::string>(nb::str(value));
    if (nb::isinstance<nb::dict>(value)) {
        Json fields = Json::object();
        for (const auto& [name, entry] : nb::cast<nb::dict>(value)) {
            fields[nb::cast<std::string>(nb::str(name))] = from_python(entry);
        }
        return fields;
    }
    if (PyNumber_Check(value.ptr()) != 0) return nb::cast<double>(nb::float_(value));
    if (nb::isinstance<nb::iterable>(value)) {
        Json list = Json::array();
        for (const nb::handle entry : value) list.push_back(from_python(entry));
        return list;
    }
    throw nb::type_error("Give text, numbers, lists, and dictionaries");
}

nb::dict to_python(const Item& item) {
    nb::dict fields;
    fields["id"] = item.id;
    fields["kind"] = item.kind;
    fields["name"] = item.name;
    fields["parent"] = item.parent;
    fields["file"] = item.file;
    fields["state"] = item.state;
    fields["note"] = item.note;
    fields["suppressed"] = item.suppressed;
    fields["tags"] = item.tags;
    fields["settings"] = to_python(item.settings);
    return fields;
}

nb::dict to_python(const HistoryLine& line) {
    nb::dict before, after, fields;
    for (const auto& [name, text] : line.change.before) before[name.c_str()] = text;
    for (const auto& [name, text] : line.change.after) after[name.c_str()] = text;
    fields["number"] = line.number;
    fields["time"] = line.time;
    fields["source"] = line.source;
    fields["command"] = line.command.name;
    fields["inputs"] = to_python(line.command.inputs);
    fields["undone"] = line.undone;
    fields["before"] = before;
    fields["after"] = after;
    return fields;
}

/// A Python function that any thread may call, copy, and let go.
class Callback {
  public:
    explicit Callback(nb::callable function)
        : function_(new nb::callable(std::move(function)), [](nb::callable* gone) {
              const nb::gil_scoped_acquire python;
              delete gone;
          }) {}

    /// An exception of the function is printed, because it cannot pass through the other threads.
    template <class... Values>
    void operator()(const Values&... values) const {
        const nb::gil_scoped_acquire python;
        try {
            (*function_)(values...);
        } catch (nb::python_error& error) {
            error.discard_as_unraisable("a listener of The Matrix");
        }
    }

  private:
    std::shared_ptr<nb::callable> function_;
};

/// Runs work on another thread, so that other Python threads go on. Ctrl+C asks the work to end, and is
/// raised when it has.
template <class Work>
auto wait_for(Progress& progress, Work work) {
    auto answer = std::async(std::launch::async, std::move(work));
    bool interrupted = false;
    while (true) {
        {
            const nb::gil_scoped_release others_may_run;
            if (answer.wait_for(std::chrono::milliseconds(100)) == std::future_status::ready) break;
        }
        // In the window, the calls that wait give it its turn, and tell of its Stop button.
        if (!interrupted && (PyErr_CheckSignals() != 0 || Py_MakePendingCalls() != 0)) {
            interrupted = true;
            PyErr_Clear();
            progress.stop = true;
        }
    }
    if (interrupted) {
        PyErr_SetNone(PyExc_KeyboardInterrupt);
        throw nb::python_error();
    }
    return answer.get();
}

/// Short work. Listeners may still need Python on another thread.
template <class Work>
auto without_python(Work work) {
    const nb::gil_scoped_release others_may_run;
    return work();
}

std::pair<nb::object, nb::list> answer(Outcome<Result> outcome) {
    const auto result = value_or_raise(std::move(outcome));
    return {to_python(result.value), python_problems(result.warnings)};
}

nb::list commands() {
    nb::list list;
    for (const auto& info : list_commands()) {
        nb::list inputs;
        for (const auto& input : info.inputs) {
            nb::dict fields;
            fields["name"] = input.name;
            fields["kind"] = input.kind;
            fields["help"] = input.help;
            fields["required"] = input.required;
            fields["standard"] = to_python(input.standard);
            fields["choices"] = input.choices;
            inputs.append(fields);
        }
        nb::dict fields;
        fields["name"] = info.name;
        fields["group"] = info.group;
        fields["label"] = info.label;
        fields["help"] = info.help;
        fields["inputs"] = inputs;
        fields["needs_project"] = info.needs_project;
        fields["changes_project"] = info.changes_project;
        fields["is_long"] = info.is_long;
        fields["command_line"] = info.command_line;
        fields["python"] = info.python;
        list.append(fields);
    }
    return list;
}

}  // namespace

void bind_session(nb::module_& m) {
    add_all_commands();
    nb::class_<Session>(m, "Session", "One open project, or none. All changes go through execute")
        .def(nb::init<std::string>(), "source"_a = "python")
        .def(
            "execute",
            [](Session& session, std::string name, nb::handle inputs, std::optional<nb::callable> progress) {
                const Command command{std::move(name),
                                      inputs.is_none() ? Json::object() : from_python(inputs)};
                Progress watched;
                if (progress) {
                    watched.tell = [call = Callback(std::move(*progress))](
                                       double share, const std::string& text) { call(share, text); };
                }
                return answer(wait_for(watched, [&] { return session.execute(command, &watched); }));
            },
            "name"_a, "inputs"_a = nb::none(), "progress"_a = nb::none(),
            "Does one command. Gives its answer and a list of warnings. progress gets a share from 0 to 1 "
            "and a text")
        .def(
            "undo",
            [](Session& s, int steps) { return answer(without_python([&] { return s.undo(steps); })); },
            "steps"_a = 1)
        .def(
            "redo",
            [](Session& s, int steps) { return answer(without_python([&] { return s.redo(steps); })); },
            "steps"_a = 1)
        .def(
            "open",
            [](Session& s, const std::filesystem::path& folder) {
                return answer(without_python([&] { return s.open(folder); }));
            },
            "folder"_a)
        .def("close", &Session::close, nb::call_guard<nb::gil_scoped_release>())
        .def_prop_ro("is_open", &Session::is_open)
        .def_prop_ro("folder", &Session::folder)
        .def_prop_ro("can_undo", &Session::can_undo)
        .def_prop_ro("can_redo", &Session::can_redo)
        .def("settings", [](const Session& s) { return to_python(s.settings()); })
        .def("items",
             [](const Session& s) {
                 nb::list list;
                 for (const auto& item : s.items()) list.append(to_python(item));
                 return list;
             })
        .def(
            "find",
            [](const Session& s, const std::string& name) { return to_python(value_or_raise(s.find(name))); },
            "id_or_name"_a)
        .def(
            "find_run",
            [](const Session& s, const std::string& name) {
                return to_python(value_or_raise(find_run(s, name)));
            },
            "name"_a, "A run by its ID or name, or the last run of a study")
        .def(
            "text", [](const Session& s, const std::string& file) { return value_or_raise(s.text(file)); },
            "file"_a, "A text file of the project, with changes that are not saved yet")
        .def("problems", [](const Session& s) { return python_problems(s.problems()); })
        .def("history",
             [](const Session& s) {
                 nb::list list;
                 for (const auto& line : s.history()) list.append(to_python(line));
                 return list;
             })
        .def(
            "subscribe",
            [](Session& s, nb::callable listener) {
                return s.subscribe([call = Callback(std::move(listener))](const ChangeEvent& event) {
                    call(event.command, event.items);
                });
            },
            "listener"_a, "The listener gets the name of each command, and the IDs of the items it changed")
        .def("unsubscribe", &Session::unsubscribe, "token"_a);

    m.def("list_commands", &commands, "Every command, with its inputs and help");
    m.def("shared_session", &shared_session, nb::rv_policy::reference,
          "The project that is open in the window, or None outside of it");
    m.def("is_trusted", &is_trusted, "project"_a,
          "False for a project from someone else: nothing in it may run");
    m.def("recent_projects", &project::recent_projects);
    m.def(
        "list_autosaves",
        [](const std::filesystem::path& folder) {
            std::vector<std::string> times;
            for (const auto& save : project::list_autosaves(folder)) times.push_back(save.time);
            return times;
        },
        "folder"_a, "Times of the automatic saves, the newest first, for OpenProject");
}
