// Commands that build a study with a list of parts. Each changes only its own lines of the study file, and is
// refused when what it wrote is wrong.
#include <algorithm>
#include <format>
#include <set>

#include "core/files/atomic_write.hpp"
#include "core/files/scratch.hpp"
#include "core/files/yaml.hpp"
#include "core/validation/study.hpp"
#include "engine/commands/inputs.hpp"
#include "engine/commands/study_commands.hpp"

namespace matrix::engine {
namespace {

using yaml::Path;

/// The text of one study, while a command changes it.
class Change {
  public:
    static Outcome<Change> of(Session& session, const std::string& wanted) {
        const auto item = session.find(wanted);
        if (!item) return item.problem();
        if (item.value().kind != "study") {
            return Problem{"E-INPUT",
                           std::format("{} is a {}, not a study", item.value().name, item.value().kind),
                           "Choose a study"};
        }
        auto text = session.text(item.value().file);
        if (!text) return text.problem();
        auto content = yaml::read(text.value(), item.value().file);
        if (!content) return content.problem();
        if (!content.value().contains("parts") && !content.value().contains("model_file")) {
            return Problem{"E-INPUT", std::format("The study \"{}\" is for one part only", item.value().name),
                           "Make one with: matrix study new NAME --part PART --kind parts"};
        }
        return Change(session, item.value(), std::move(text.value()), std::move(content.value()));
    }

    [[nodiscard]] const Json& content() const { return content_; }
    [[nodiscard]] std::size_t count(const Path& list) const {
        const auto* found = yaml::find(content_, list);
        return found != nullptr && found->is_array() ? found->size() : 0;
    }
    /// The number of a step from its name or number. The last one if none is named.
    [[nodiscard]] Outcome<std::size_t> step(const std::string& wanted) const {
        const auto steps = content_.value("steps", Json::array());
        for (std::size_t i = 0; i < steps.size(); ++i) {
            if (steps[i].value("id", "") == wanted || std::to_string(i + 1) == wanted) return i;
        }
        if (wanted.empty() && !steps.empty()) return steps.size() - 1;
        return Problem{"E-NOTFOUND", std::format("The study has no step \"{}\"", wanted),
                       "Add it with AddStep"};
    }
    std::optional<Problem> set(const Path& path, const Json& value) {
        const auto changed = yaml::set(text_, path, value);
        if (!changed) return changed.problem();
        text_ = changed.value();
        return std::nullopt;
    }

    /// Reads the new text as a run would. Only mistakes in what was changed refuse it, because a study is
    /// built piece by piece.
    Outcome<Result> finish(const std::string& field, Json value) {
        files::ScratchFolder folder;
        const auto file = folder.path() / "study.yaml";
        if (const auto written = files::write_safely(file, text_); !written) return written.problem();
        const auto reading = validation::read_study(file, {session_->folder(), session_->items()});
        if (!reading) return reading.problem();
        for (const auto& one : reading.value().problems) {
            if (one.stops && one.field.starts_with(field)) return Problem(one);
        }
        if (const auto written = session_->write_text(item_.file, text_); !written) return written;
        value["study"] = item_.id;
        value["place"] = field;
        return Result{std::move(value), {}};
    }

  private:
    Change(Session& session, Item item, std::string text, Json content)
        : session_(&session), item_(std::move(item)), text_(std::move(text)), content_(std::move(content)) {}

    Session* session_;
    Item item_;
    std::string text_;
    Json content_;
};

/// A value as typed: text such as "[0 N, 0 N, -5 N]" is a list.
Json as_typed(const Json& value) {
    if (value.is_object()) {
        Json all = Json::object();
        for (const auto& [name, one] : value.items()) all[name] = as_typed(one);
        return all;
    }
    if (!value.is_string()) return value;
    const auto& text = value.get_ref<const std::string&>();
    if (text.empty() || (text.front() != '[' && text.front() != '{')) return value;
    const auto read = yaml::read(text, "value");
    return read ? read.value() : value;
}

const Json* given(const Json& inputs, const char* name) {
    const auto found = inputs.find(name);
    return found == inputs.end() || found->is_null() || *found == "" ? nullptr : &*found;
}

/// Adds one entry to a list of the study.
Outcome<Result> append(Change& change, const Path& list, const Json& one) {
    const auto count = change.count(list);
    Path path = list;
    path.push_back(std::format("[{}]", count));
    if (auto problem = count == 0 ? change.set(list, Json::array({one})) : change.set(path, one))
        return *problem;
    std::string field;  // the check counts from 1
    for (const auto& part : list) {
        const bool number = part.starts_with('[');
        if (number) {
            field += std::format("[{}]", std::stoul(part.substr(1)) + 1);
        } else {
            field += (field.empty() ? "" : ".") + part;
        }
    }
    return change.finish(std::format("{}[{}]", field, count + 1), {{"number", count + 1}});
}

Outcome<Path> conditions_of(const Change& change, const Json& inputs) {
    if (flag_in(inputs, "always", false)) return Path{"conditions"};
    const auto step = change.step(text_in(inputs, "step"));
    if (!step) return step.problem();
    return Path{"steps", std::format("[{}]", step.value()), "conditions"};
}

/// A name that no other condition of the study has.
std::string free_name(const Json& content, const std::string& wanted) {
    std::set<std::string> taken;
    const auto note = [&](const Json& block) {
        for (const auto& one : block.value("conditions", Json::array())) taken.insert(one.value("name", ""));
    };
    note(content);
    for (const auto& step : content.value("steps", Json::array())) note(step);
    std::string name = wanted;
    for (int i = 2; taken.contains(name); ++i) name = std::format("{} {}", wanted, i);
    return name;
}

Json condition_base(const Change& change, const Json& inputs, const std::string& kind,
                    const std::string& where) {
    const auto own = text_in(inputs, "name");
    const auto start = where.empty() ? kind : kind + " " + where;
    return {{"kind", kind}, {"name", own.empty() ? free_name(change.content(), start) : own}};
}

void take(const Json& inputs, Json& into, std::initializer_list<const char*> names) {
    for (const auto* name : names) {
        if (const auto* value = given(inputs, name)) into[name] = as_typed(*value);
    }
}

Outcome<Result> add_condition(Session& session, const Json& inputs, Progress&) {
    auto change = Change::of(session, text_in(inputs, "study"));
    if (!change) return change.problem();
    const auto list = conditions_of(change.value(), inputs);
    if (!list) return list.problem();
    const auto where = as_typed(inputs.at("region"));
    auto one = condition_base(change.value(), inputs, text_in(inputs, "kind"),
                              where.is_string() ? where.get<std::string>() : "");
    one["where"] = where;
    take(inputs, one, {"value", "axes", "over_time"});
    if (const auto* own = given(inputs, "own")) one.update(as_typed(*own));
    return append(change.value(), list.value(), one);
}

Outcome<Result> add_contact(Session& session, const Json& inputs, Progress&) {
    auto change = Change::of(session, text_in(inputs, "study"));
    if (!change) return change.problem();
    const auto list = conditions_of(change.value(), inputs);
    if (!list) return list.problem();
    auto one = condition_base(change.value(), inputs, "contact", "");
    one["where"] = Json::array();
    for (const char* side : {"a", "b"}) {
        const auto item = session.find(text_in(inputs, side));
        one["where"].push_back(item ? item.value().name : text_in(inputs, side));
    }
    one["how"] = text_in(inputs, "kind");
    if (const auto* friction = given(inputs, "friction")) one["friction"] = *friction;
    if (const auto* own = given(inputs, "own")) one.update(as_typed(*own));
    return append(change.value(), list.value(), one);
}

/// The solver of the study, whose words the values of a feature are.
Outcome<std::string> solver_of(const Change& change) {
    const auto steps = change.content().value("steps", Json::array());
    if (steps.empty()) return Problem{"E-INPUT", "The study has no step", "Add one with AddStep"};
    return steps[0].value("solver", "");
}

Outcome<Result> add_physics(Session& session, const Json& inputs, Progress&) {
    auto change = Change::of(session, text_in(inputs, "study"));
    if (!change) return change.problem();
    const auto list = conditions_of(change.value(), inputs);
    if (!list) return list.problem();
    const auto solver = solver_of(change.value());
    if (!solver) return solver.problem();
    const auto feature = text_in(inputs, "feature");
    auto one = condition_base(change.value(), inputs, "feature", "");
    if (text_in(inputs, "name").empty()) {
        one["name"] = free_name(change.value().content(), feature.substr(feature.find('/') + 1));
    }
    if (const auto* where = given(inputs, "region")) one["where"] = as_typed(*where);
    Json own{{"feature", feature}};
    if (const auto* values = given(inputs, "values")) {
        const auto typed = as_typed(*values);
        if (!typed.is_object())
            return Problem{"E-INPUT", "values must be a table", "Give each as NAME=VALUE"};
        own.update(typed);
    }
    one[solver.value()] = std::move(own);
    return append(change.value(), list.value(), one);
}

Outcome<Result> add_part(Session& session, const Json& inputs, Progress&) {
    auto change = Change::of(session, text_in(inputs, "study"));
    if (!change) return change.problem();
    const auto part = session.find(text_in(inputs, "part"));
    if (!part) return part.problem();
    Json one{{"item", part.value().id}};
    take(inputs, one, {"mesh", "material"});
    if (flag_in(inputs, "rigid", false)) one["rigid"] = true;
    return append(change.value(), {"parts"}, one);
}

Outcome<Result> add_step(Session& session, const Json& inputs, Progress&) {
    auto change = Change::of(session, text_in(inputs, "study"));
    if (!change) return change.problem();
    const auto steps = change.value().content().value("steps", Json::array());
    Json one{{"id", text_in(inputs, "name")}};
    for (const char* name : {"solver", "physics"}) {
        if (!steps.empty() && steps[0].contains(name)) one[name] = steps[0][name];
    }
    take(inputs, one, {"end_time"});
    if (const auto* number = given(inputs, "steps")) one["settings"]["steps"] = *number;
    if (flag_in(inputs, "dynamic", false)) one["settings"]["dynamic"] = true;
    return append(change.value(), {"steps"}, one);
}

Outcome<Result> set_curve(Session& session, const Json& inputs, Progress&) {
    auto change = Change::of(session, text_in(inputs, "study"));
    if (!change) return change.problem();
    const auto name = text_in(inputs, "name");
    if (!validation::is_file_name(name)) {
        return Problem{"E-INPUT", std::format("\"{}\" cannot be the name of a curve", name),
                       "Use letters, digits, - and _"};
    }
    Json one{{"points", as_typed(inputs.at("points"))}};
    if (const auto shape = text_in(inputs, "shape"); !shape.empty() && shape != "straight")
        one["shape"] = shape;
    if (auto problem = change.value().set({"curves", name}, one)) return *problem;
    return change.value().finish("curves." + name, {{"name", name}});
}

Outcome<Result> choose_outputs(Session& session, const Json& inputs, Progress&) {
    auto change = Change::of(session, text_in(inputs, "study"));
    if (!change) return change.problem();
    Json outputs = change.value().content().value("outputs", Json::object());
    if (const auto* values = given(inputs, "values")) outputs["values"] = as_typed(*values);
    int ways = 0;
    for (const char* name : {"every_steps", "every", "at"}) ways += given(inputs, name) != nullptr ? 1 : 0;
    if (ways > 1) {
        return Problem{"E-INPUT", "Two ways to say when to save",
                       "Give only one of every_steps, every, and at"};
    }
    if (ways == 1) {
        for (const char* name : {"every_steps", "every", "at"}) outputs.erase(name);
        take(inputs, outputs, {"every_steps", "every", "at"});
    }
    if (const auto* own = given(inputs, "own")) {
        const auto solver = solver_of(change.value());
        if (!solver) return solver.problem();
        outputs[solver.value()] = as_typed(*own);
    }
    if (auto problem = change.value().set({"outputs"}, outputs)) return *problem;
    return change.value().finish("outputs", {{"outputs", outputs}});
}

}  // namespace
}  // namespace matrix::engine

namespace matrix {

void add_setup_commands() {
    using namespace engine;
    const InputInfo study{"study", "item", "The study", true, nullptr, {}};
    const auto step = optional("step", "text", "Name or number of the step. Else the last one");
    const auto always = optional("always", "flag", "It acts in every step", false);
    const auto name = optional("name", "text", "A name of your own");
    const auto own = optional("own", "table", "More settings, under the name of the solver");
    const auto add = [](std::string command, std::string label, std::string help,
                        std::vector<InputInfo> inputs, std::string line, std::string python,
                        Handler handler) {
        add_command({.name = std::move(command),
                     .group = "Physics and materials",
                     .label = std::move(label),
                     .help = std::move(help),
                     .inputs = std::move(inputs),
                     .changes_project = true,
                     .command_line = std::move(line),
                     .python = std::move(python)},
                    std::move(handler));
    };
    const InputInfo needed_region{"region", "any",   "A named region or part, or a list of them",
                                  true,     nullptr, {}};
    add("AddPart", "Add part", "Puts one more part into a study.",
        {study,
         {"part", "item", "The part", true, nullptr, {}},
         optional("material", "text", "Its material. Else the one that the part has in the project"),
         optional("mesh", "item", "One of its meshes. Else the last one that fits"),
         optional("rigid", "flag", "It moves, but keeps its shape", false)},
        "matrix study part STUDY PART", "study.add_part(part)", add_part);
    std::vector<std::string> kinds;
    for (const auto& kind : validation::condition_kinds()) {
        if (kind.name != "contact") kinds.push_back(kind.name);
    }
    InputInfo kind{"kind", "choice", "What happens there", true, nullptr, std::move(kinds)};
    auto axes = optional("axes", "choice", "Directions that a hold keeps. Else all three");
    axes.choices = {"xyz", "xy", "xz", "yz", "x", "y", "z"};
    add("AddCondition", "Add condition", "Holds, moves, loads, or presses a named region.",
        {study, std::move(kind), needed_region,
         optional("value", "any", "With its unit: one value, or three along x, y, and z"), std::move(axes),
         name, step, always, optional("over_time", "text", "A curve that the value follows"), own},
        "matrix study condition STUDY KIND REGION --value VALUE", "study.add_condition(kind, region, value)",
        add_condition);
    add("AddContact", "Add contact", "Lets two regions touch, sliding or tied to each other.",
        {study,
         {"a", "item", "The first region", true, nullptr, {}},
         {"b", "item", "The second region", true, nullptr, {}},
         {"kind", "choice", "How they touch", false, "sliding", {"sliding", "tied"}},
         optional("friction", "number", "Sideways force as a share of the pressing force"),
         name,
         step,
         always,
         own},
        "matrix study contact STUDY A B --kind tied", "study.add_contact(a, b, kind)", add_contact);
    add("AddPhysics", "Add physics", "Adds any feature of the solver, with its own settings.",
        {study,
         {"feature", "text", "Its name in the list of the solver, such as load/pressure", true, nullptr, {}},
         optional("region", "any", "Where it acts: a region or part, or two of them"),
         optional("values", "table", "Its settings by name, with units"),
         name,
         step,
         always},
        "matrix study feature STUDY FEATURE --region REGION NAME=VALUE", "study.add_physics(region, feature)",
        add_physics);
    add("AddStep", "Add step", "Adds a step after the last one, with the same solver.",
        {study,
         {"name", "text", "Its name", true, nullptr, {}},
         optional("end_time", "time", "How long it lasts. Else 1 s"),
         optional("steps", "whole", "Solved in this many small steps. Else 10"),
         optional("dynamic", "flag", "Mass resists a change of speed", false)},
        "matrix study step STUDY NAME --end-time TIME", "study.add_step(name)", add_step);
    InputInfo shape{"shape", "choice",   "Between the points",
                    false,   "straight", {"straight", "steps", "smooth"}};
    add("SetCurve", "Load curve", "Says how a value changes over time.",
        {study,
         {"name", "text", "Its name", true, nullptr, {}},
         {"points", "any", "Pairs of a time and a number, such as [[0 s, 0], [1 s, 1]]", true, nullptr, {}},
         std::move(shape)},
        "matrix study curve STUDY NAME POINTS", "study.set_curve(name, points)", set_curve);
    add("ChooseOutputs", "Outputs", "Chooses the values that are saved, and when.",
        {study, optional("values", "any", "A list such as [movement, stress]"),
         optional("every_steps", "whole", "Saves every so many steps"),
         optional("every", "time", "Saves at even times, such as 0.1 s"),
         optional("at", "any", "Saves at these times, such as [0.2 s, 1 s]"),
         optional("own", "any", "A list of more values, by their names in the solver")},
        "matrix study outputs STUDY --values movement,stress --every 0.1s",
        "study.choose_outputs(values, every)", choose_outputs);
}

}  // namespace matrix
