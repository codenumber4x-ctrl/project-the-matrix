#include "core/validation/setup.hpp"

#include <algorithm>
#include <cmath>
#include <format>
#include <mutex>

namespace matrix::validation {
namespace {

std::mutex lock;

std::vector<ConditionKind>& kinds() {
    static std::vector<ConditionKind> all{
        {"hold", "", 1, "It does not move along the axes"},
        {"move", "length", 3, "It moves this far along x, y, and z"},
        {"load", "force", 3, "Force along x, y, and z, shared by the whole region"},
        {"pressure", "pressure", 1, "Pressing on the region from outside"},
        {"contact", "", 1, "Two regions that touch, sliding or tied"},
        {"gravity", "acceleration", 3, "Pulls the whole part, such as 9.81 m/s^2 downwards"},
        {"temperature", "temperature", 1, "It is kept at this temperature"},
        {"spring", "stiffness", 1,
         "Springs from each point of the first region to the second, together this stiff"},
        {"speed", "speed", 3, "Speed of the fluid along x, y, and z"}};
    return all;
}

}  // namespace

std::vector<ConditionKind> condition_kinds() {
    const std::scoped_lock held(lock);
    return kinds();
}

std::optional<Problem> add_condition_kind(ConditionKind kind) {
    const std::scoped_lock held(lock);
    const auto there = std::ranges::find(kinds(), kind.name, &ConditionKind::name);
    if (there == kinds().end()) {
        kinds().push_back(std::move(kind));
        return std::nullopt;
    }
    if (there->quantity == kind.quantity && there->count == kind.count) return std::nullopt;
    return Problem{"E-INPUT", std::format("There is another kind of condition named \"{}\"", kind.name),
                   "Give the new one its own name"};
}

double Setup::end_s() const {
    double end = 0.0;
    for (const auto& step : steps) end += step.end_time_s;
    return end;
}

std::vector<double> Setup::wanted_times() const {
    if (outputs.every_steps > 0) return {};
    const double end = end_s();
    std::vector<double> times = outputs.at_s;
    if (times.empty() && outputs.every_s > 0.0) {
        const auto count = static_cast<int>(std::floor(end / outputs.every_s * (1 + 1e-9)));
        for (int i = 1; i <= count; ++i) times.push_back(i * outputs.every_s);
    }
    if (!times.empty() && times.back() >= end * (1 - 1e-9)) times.pop_back();
    times.push_back(end);
    return times;
}

std::size_t Setup::step_at(double time_s) const {
    double end = 0.0;
    for (std::size_t i = 0; i < steps.size(); ++i) {
        end += steps[i].end_time_s;
        if (time_s <= end * (1 + 1e-9)) return i;
    }
    return steps.empty() ? 0 : steps.size() - 1;
}

double Setup::start_s(std::size_t step) const {
    double start = 0.0;
    for (std::size_t i = 0; i < step && i < steps.size(); ++i) start += steps[i].end_time_s;
    return start;
}

double Setup::share_at(const SetupCondition& condition, std::size_t first_step, double time_s) const {
    const auto own = std::ranges::find(curves, condition.over_time, &SetupCurve::name);
    SetupCurve even;
    if (own == curves.end()) {
        const double start = start_s(first_step);
        even.points = {{start, 0.0}, {start + steps.at(first_step).end_time_s, 1.0}};
    }
    const auto& curve = own == curves.end() ? even : *own;
    const auto after = std::ranges::find_if(curve.points, [&](const auto& pair) { return pair[0] > time_s; });
    if (after == curve.points.begin()) return curve.points.front()[1];
    if (after == curve.points.end()) return curve.points.back()[1];
    const auto &before = *(after - 1), &next = *after;
    if (curve.shape == "steps") return time_s > before[0] ? next[1] : before[1];
    double way = (time_s - before[0]) / (next[0] - before[0]);
    if (curve.shape == "smooth") way = way * way * way * (10.0 - 15.0 * way + 6.0 * way * way);
    return before[1] + way * (next[1] - before[1]);
}

Json as_json(const Setup& setup) {
    const auto conditions_of = [](const std::vector<SetupCondition>& list) {
        Json all = Json::array();
        for (const auto& one : list) {
            Json entry{{"name", one.name}, {"kind", one.kind}, {"where", one.where}};
            if (!one.value.empty()) entry["value"] = one.value;
            if (!one.over_time.empty()) entry["over_time"] = one.over_time;
            if (one.kind == "hold") entry["axes"] = one.axes;
            if (one.kind == "contact") entry.update({{"how", one.how}, {"friction", one.friction}});
            entry.update(one.tools);
            all.push_back(std::move(entry));
        }
        return all;
    };
    Json all = Json::object();
    if (!setup.model_file.empty()) all["model_file"] = setup.model_file.filename().string();
    all["parts"] = Json::array();
    for (const auto& one : setup.parts) {
        all["parts"].push_back({{"name", one.name},
                                {"item", one.item},
                                {"mesh", one.mesh},
                                {"material", one.material},
                                {"rigid", one.rigid}});
    }
    all["regions"] = Json::array();
    for (const auto& one : setup.regions) {
        all["regions"].push_back({{"name", one.name}, {"item", one.item}, {"part", one.part}});
    }
    all["materials"] = Json::object();
    for (const auto& one : setup.materials) {
        Json entry = one.values;
        if (entry.is_null()) entry = Json::object();
        entry.update(one.tools);
        all["materials"][one.name] = std::move(entry);
    }
    all["curves"] = Json::object();
    for (const auto& one : setup.curves) {
        all["curves"][one.name] = {{"points", one.points}, {"shape", one.shape}};
    }
    all["conditions"] = conditions_of(setup.conditions);
    all["steps"] = Json::array();
    for (const auto& one : setup.steps) {
        Json entry{{"id", one.id},          {"solver", one.solver},         {"physics", one.physics},
                   {"steady", one.steady},  {"end_time_s", one.end_time_s}, {"steps", one.steps},
                   {"dynamic", one.dynamic}};
        entry["conditions"] = conditions_of(one.conditions);
        entry.update(one.tools);
        all["steps"].push_back(std::move(entry));
    }
    all["outputs"] = {{"values", setup.outputs.values},
                      {"every_steps", setup.outputs.every_steps},
                      {"every_s", setup.outputs.every_s},
                      {"at_s", setup.outputs.at_s}};
    all["outputs"].update(setup.outputs.tools);
    return all;
}

}  // namespace matrix::validation
