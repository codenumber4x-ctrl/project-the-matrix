#include "core/results/compare.hpp"

#include <algorithm>
#include <cmath>
#include <format>

#include "core/files/fingerprint.hpp"
#include "core/files/yaml.hpp"

namespace matrix::results {
namespace {

/// Every single value with its full name, such as conditions[1].value[2]
void flatten(const Json& value, const std::string& name, Json& flat) {
    if (value.is_object()) {
        for (const auto& [key, one] : value.items())
            flatten(one, name.empty() ? key : name + "." + key, flat);
    } else if (value.is_array()) {
        for (std::size_t i = 0; i < value.size(); ++i)
            flatten(value[i], std::format("{}[{}]", name, i), flat);
    } else {
        flat[name] = value;
    }
}

Json differences(const Json& a, const Json& b) {
    Json first = Json::object(), second = Json::object(), found = Json::array();
    flatten(a, "", first);
    flatten(b, "", second);
    const auto get = [](const Json& flat, const std::string& name) {
        const auto value = flat.find(name);
        return value == flat.end() ? Json() : *value;
    };
    for (const auto& [name, value] : first.items()) {
        if (const auto other = get(second, name); other != value) {
            found.push_back({{"name", name}, {"first", value}, {"second", other}});
        }
    }
    for (const auto& [name, value] : second.items()) {
        if (!first.contains(name)) found.push_back({{"name", name}, {"first", nullptr}, {"second", value}});
    }
    return found;
}

Outcome<Json> settings_of(const Run& run) {
    const auto file = run.folder() / "settings.yaml";
    const auto text = files::read_all(file);
    if (!text) {
        return Problem{"E-RESULT",
                       std::format("{} does not hold the settings of the run", run.folder().string()),
                       "Give the folder of a finished run"};
    }
    return yaml::read(text.value(), file.string());
}

Json part_of(const Json& summary, const char* name) { return summary.value(name, Json::object()); }

}  // namespace

Outcome<Json> compare_runs(const Run& a, const Run& b) {
    const auto first = settings_of(a), second = settings_of(b);
    if (!first) return first.problem();
    if (!second) return second.problem();
    Json answer{{"first", a.id()},
                {"second", b.id()},
                {"settings", differences(first.value(), second.value())},
                {"versions", differences(part_of(a.summary(), "versions"), part_of(b.summary(), "versions"))},
                {"results", differences(part_of(a.summary(), "results"), part_of(b.summary(), "results"))},
                {"same_mesh", a.points() == b.points() && a.elements() == b.elements()},
                {"fields", Json::array()}};
    if (!answer["same_mesh"].get<bool>()) return answer;
    for (const auto& info : a.fields()) {
        const auto one = a.field(info.full_name()), other = b.field(info.full_name());
        if (!other || other.value().values.size() != one.value().values.size()) continue;
        double largest = 0.0, scale = 0.0;
        std::size_t where = 0;
        for (std::size_t i = 0; i < one.value().values.size(); ++i) {
            const double difference = std::abs(one.value().values[i] - other.value().values[i]);
            scale = std::max({scale, std::abs(one.value().values[i]), std::abs(other.value().values[i])});
            if (difference > largest) {
                largest = difference;
                where = i / info.width;
            }
        }
        answer["fields"].push_back({{"name", info.name},
                                    {"unit", info.unit},
                                    {"largest_difference", largest},
                                    {"share_of_largest_value", scale > 0.0 ? largest / scale : 0.0},
                                    {info.on_points ? "point" : "element", where}});
    }
    return answer;
}

Json check_run(const Run& run) {
    Json checks = Json::array();
    const auto add = [&](const char* name, const Json& passed, const std::string& text) {
        checks.push_back({{"name", name}, {"passed", passed}, {"text", text}});
    };
    std::size_t broken = 0;
    for (const auto& info : run.fields()) {
        const auto field = run.field(info.full_name());
        broken += static_cast<std::size_t>(
            std::ranges::count_if(field.value().values, [](double value) { return !std::isfinite(value); }));
    }
    add("numbers", broken == 0,
        broken == 0 ? "All values are numbers" : std::format("{} values are not numbers", broken));

    // The files must still be those that the run wrote.
    const auto prints = part_of(run.summary(), "outputs_sha256");
    std::string changed;
    for (const auto& [name, print] : prints.items()) {
        const auto now = files::fingerprint(run.folder() / name);
        if (!now || Json(now.value()) != print) changed += (changed.empty() ? "" : ", ") + name;
    }
    add("files", prints.empty() ? Json() : Json(changed.empty()),
        prints.empty()    ? "The run did not note its files"
        : changed.empty() ? "The files are as the run wrote them"
                          : std::format("Changed or missing since the run: {}", changed));

    const auto balance = part_of(run.summary(), "balance");
    if (!balance.contains("passed")) {
        add("force balance", nullptr, "The run did not note its forces");
    } else {
        const auto left = balance.value("force_left_over", Json());
        add("force balance", balance["passed"],
            left.is_number()
                ? std::format("{:.1e} of the force through the part is left over, {:.0e} is allowed",
                              left.get<double>(), balance.value("limit", 0.0))
                : std::string("No force acts on the part. What is left is rounding"));
    }

    if (const auto volume = run.field("volume ratio")) {
        const double low = extreme(run, volume.value(), false).value,
                     high = extreme(run, volume.value(), true).value;
        add("volume", low > 0.9 && high < 1.1,
            std::format(
                "Elements have {:.3f} to {:.3f} of their first volume. Bone and muscle hardly change theirs",
                low, high));
    }
    const bool passed =
        std::ranges::none_of(checks, [](const Json& check) { return check["passed"] == Json(false); });
    return {{"run", run.id()},
            {"passed", passed},
            {"checks", checks},
            {"warnings", run.summary().value("warnings", Json::array())}};
}

}  // namespace matrix::results
