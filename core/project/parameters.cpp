#include "core/project/parameters.hpp"

#include <algorithm>
#include <format>

#include "core/commands/closest.hpp"
#include "core/files/atomic_write.hpp"
#include "core/files/contains.hpp"
#include "core/files/yaml.hpp"
#include "core/units/expression.hpp"

namespace matrix::project {
namespace {

using units::Quantity;

Outcome<Quantity> evaluate_within(const std::string& text, const Json& parameters,
                                  std::vector<std::string>& open) {
    return units::evaluate(text, [&](const std::string& name) -> Outcome<Quantity> {
        const Json* value = yaml::find(parameters, {name, "value"});
        if (value == nullptr) {
            std::vector<std::string> known;
            for (const auto& [other, unused] : parameters.items()) known.push_back(other);
            return Problem{
                "E-INPUT",
                std::format("\"{}\" is no parameter and no unit{}", name, did_you_mean(name, known)),
                "Choose a parameter, or add this one first"};
        }
        if (holds(open, name)) {
            std::string circle;
            for (const auto& step : open) circle += step + " uses ";
            return Problem{"E-INPUT", std::format("The formulas go round in a circle: {}{}", circle, name),
                           "Give one of them a plain value"};
        }
        open.push_back(name);
        auto result =
            evaluate_within(value->is_string() ? value->get<std::string>() : value->dump(), parameters, open);
        open.pop_back();
        return result;
    });
}

/// One line of a table. Quotes hold commas together, and two quotes stand for one.
std::vector<std::string> split(const std::string& line) {
    std::vector<std::string> cells(1);
    bool quoted = false;
    for (std::size_t i = 0; i < line.size(); ++i) {
        const char c = line[i];
        if (c == '"' && quoted && i + 1 < line.size() && line[i + 1] == '"') {
            cells.back() += line[++i];
        } else if (c == '"') {
            quoted = !quoted;
        } else if (c == ',' && !quoted) {
            cells.emplace_back();
        } else if (c != '\r') {
            cells.back() += c;
        }
    }
    for (auto& cell : cells) {
        cell.erase(0, std::min(cell.find_first_not_of(' '), cell.size()));
        cell.erase(cell.find_last_not_of(' ') + 1);
    }
    return cells;
}

}  // namespace

Outcome<Quantity> evaluate(const std::string& text, const Json& parameters) {
    std::vector<std::string> open;
    return evaluate_within(text, parameters, open);
}

Outcome<std::vector<Parameter>> load_table(const std::filesystem::path& path) {
    const auto text = files::read_all(path);
    if (!text) return text.problem();
    std::vector<Parameter> parameters;
    std::vector<std::string> header;
    std::size_t begin = 0;
    for (int number = 1; begin < text.value().size(); ++number) {
        const auto end = std::min(text.value().find('\n', begin), text.value().size());
        const auto cells = split(text.value().substr(begin, end - begin));
        begin = end + 1;
        if (cells.size() == 1 && cells.front().empty()) continue;
        if (header.empty()) {
            header = cells;
            if (holds(header, "name") && holds(header, "value")) continue;
            return Problem{"E-READ", std::format("{} has no columns called name and value", path.string()),
                           "Start the table with a line: name,value,unit,meaning"};
        }
        if (cells.size() != header.size()) {
            return Problem{"E-READ",
                           std::format("{}, line {}: {} cells, but there are {} columns", path.string(),
                                       number, cells.size(), header.size()),
                           "Correct this line. Text with a comma needs quotes"};
        }
        const auto cell = [&](const char* name) {
            const auto found = std::ranges::find(header, name);
            return found == header.end() ? std::string()
                                         : cells[static_cast<std::size_t>(found - header.begin())];
        };
        const std::string unit = cell("unit");
        parameters.push_back(
            {cell("name"), cell("value") + (unit.empty() ? "" : " " + unit), cell("meaning")});
    }
    return parameters;
}

}  // namespace matrix::project
