#include "adapters/commands/result_inputs.hpp"

#include <format>
#include <sstream>

#include "core/units/quantity.hpp"

namespace matrix::inputs {

namespace fs = std::filesystem;
using results::Field;
using results::Point;
using results::Run;

std::string text(const Json& inputs, const char* name) {
    const auto value = inputs.find(name);
    return value == inputs.end() || !value->is_string() ? "" : value->get<std::string>();
}

Outcome<fs::path> place_of(const Session& session, const std::string& run) {
    const auto item = session.is_open() ? find_run(session, run) : Outcome<Item>(Problem{});
    if (item) {
        const auto& file = item.value().file;
        return session.folder() / (file.empty() ? "runs/" + item.value().id : file);
    }
    if (const auto path = fs::absolute(run); fs::exists(path)) return path;
    if (session.is_open() && session.find(run)) return item.problem();
    return Problem{"E-NOTFOUND", std::format("There is no run {}", run), "Give its name, or its folder"};
}

Outcome<Run> run_in(const Session& session, const Json& inputs, const char* name) {
    const auto place = place_of(session, text(inputs, name));
    if (!place) return place.problem();
    return Run::open(place.value());
}

Outcome<Field> numbers_of(const Run& run, const Json& inputs) {
    const auto field = run.field(text(inputs, "field"));
    if (!field) return field.problem();
    return results::one_part(field.value(), text(inputs, "part"));
}

Outcome<Point> point_in(const Json& inputs, const char* name) {
    Json list = Json::array();
    if (inputs.at(name).is_array()) {
        list = inputs.at(name);
    } else {
        std::istringstream words(text(inputs, name));
        for (std::string word; std::getline(words, word, ',');) list.push_back(word);
    }
    if (list.size() != 3) {
        return Problem{"E-INPUT", std::format("{} needs three lengths", name),
                       "For example: 10 mm, 0 mm, 5 mm"};
    }
    Point point{};
    for (std::size_t i = 0; i < 3; ++i) {
        const auto length = units::parse_quantity(
            list[i].is_string() ? list[i].get<std::string>() : list[i].dump(), units::kLength);
        if (!length) return length.problem();
        point[i] = length.value().si;
    }
    return point;
}

std::optional<Problem> would_replace(const Json& inputs, const std::string& target) {
    if (target.empty() || inputs.value("yes", false) || !fs::exists(target)) return std::nullopt;
    return Problem{"E-DECLINED", std::format("{} exists already", target), "To replace it, add yes"};
}

}  // namespace matrix::inputs
