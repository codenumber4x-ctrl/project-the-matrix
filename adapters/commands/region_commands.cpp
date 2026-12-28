#include "adapters/commands/region_commands.hpp"

#include <algorithm>
#include <format>

#include "adapters/commands/part_files.hpp"
#include "core/commands/handlers.hpp"
#include "core/files/yaml.hpp"
#include "core/geometry/mesh/quality.hpp"
#include "core/geometry/mesh/select.hpp"
#include "core/units/quantity.hpp"

namespace matrix {
namespace commands {
namespace {

using geometry::Point;
using geometry::RegionKind;
using geometry::Selectable;

/// A number is in SI. Text needs its unit.
Outcome<double> amount(const Json& value, const units::Dimension& dimension) {
    if (value.is_number()) return value.get<double>();
    if (!value.is_string()) return Problem{"E-INPUT", value.dump() + " is not a value", "Write it like 2 mm"};
    const auto read = units::parse_quantity(value.get<std::string>(), dimension);
    if (!read) return read.problem();
    return read.value().si;
}

/// The words a person uses, and those in the file.
struct Word {
    const char* ours;
    const char* in_file;
    const units::Dimension& dimension;
};
const Word kWords[] = {{"distance", "distance_m", units::kLength}, {"angle", "angle_rad", units::kNone},
                       {"from", "low_m", units::kLength},          {"to", "high_m", units::kLength},
                       {"place", "place", units::kLength},         {"low", "low", units::kLength},
                       {"high", "high", units::kLength},           {"direction", "direction", units::kNone}};

/// Between two shares of the length along a direction, or along the longest one.
std::optional<Problem> put_share(Json& rule, const Selectable& shape, const std::vector<Point>& outline) {
    const auto share = rule["share"];
    if (!share.is_array() || share.size() != 2 || !share[0].is_number() || !share[1].is_number()) {
        return Problem{"E-INPUT", "A share is two numbers from 0 to 1", "Such as share: [0, 0.1]"};
    }
    if (!rule.contains("direction")) rule["direction"] = geometry::long_axis(outline);
    Point direction{};
    for (std::size_t i = 0; i < 3; ++i) direction[i] = rule["direction"].at(i).get<double>();
    direction = (1.0 / geometry::length(direction)) * direction;
    const auto [low, high] =
        std::ranges::minmax(shape.points, {}, [&](const Point& p) { return geometry::dot(p, direction); });
    const double start = geometry::dot(low, direction), all = geometry::dot(high, direction) - start;
    const double little = 1e-9 * all;  // so that the end itself is in it
    rule["low_m"] = start + share[0].get<double>() * all - little;
    rule["high_m"] = start + share[1].get<double>() * all + little;
    rule.erase("share");
    return std::nullopt;
}

Outcome<geometry::SelectRule> rule_of(Json rule, const Selectable& shape, const std::vector<Point>& outline) {
    if (rule.is_string()) rule = {{"by", rule}};
    if (!rule.is_object()) {
        return Problem{"E-INPUT", "A rule is a table",
                       "Such as {by: side, direction: [0, 0, 1], angle: 20 deg}"};
    }
    for (const auto& word : kWords) {
        if (!rule.contains(word.ours)) continue;
        Json value = rule[word.ours];
        if (value.is_array()) {
            for (auto& one : value) {
                const auto number = amount(one, word.dimension);
                if (!number) return number.problem();
                one = number.value();
            }
        } else {
            const auto number = amount(value, word.dimension);
            if (!number) return number.problem();
            value = number.value();
        }
        rule.erase(word.ours);
        rule[word.in_file] = std::move(value);
    }
    if (rule.contains("direction") && (!rule["direction"].is_array() || rule["direction"].size() != 3)) {
        return Problem{"E-INPUT", "A direction is three numbers", "Such as [0, 0, 1]"};
    }
    if (rule.contains("share")) {
        if (auto problem = put_share(rule, shape, outline)) return *problem;
    }
    return geometry::read_rule(rule);
}

Outcome<Selectable> shape_of(const Session& session, const Item& item) {
    const auto read = read_item(session.folder(), item);
    if (!read) return read.problem();
    if (read.value().parts.size() == 1 && read.value().parts.front().mesh) {
        return Selectable::from(*read.value().parts.front().mesh);
    }
    return Selectable::from(geometry::joined(read.value()));
}

Json facts(const Selectable& shape, RegionKind kind, const geometry::Matched& found) {
    Json all{{"kind", name_of(kind)}, {"count", found.chosen.size()}, {"found", found.share}};
    if (kind == RegionKind::kFaces) all["area_m2"] = area_of(shape, found.chosen);
    return all;
}

/// A name must lead to one place only, because studies name regions and parts.
Outcome<Item> item_for(Session& session, const std::string& name, const Item& part) {
    if (name.empty() || name.find_first_of("[]{},:#\"'\n") != std::string::npos) {
        return Problem{"E-INPUT", std::format("\"{}\" cannot be the name of a region", name),
                       "Use letters, digits, spaces, - and _"};
    }
    for (const auto& other : session.items()) {
        if (other.name != name || (other.kind != "region" && other.kind != "part")) continue;
        if (other.kind == "region" && other.parent == part.id) return other;  // chosen again
        return Problem{"E-INPUT", std::format("There is a {} \"{}\" already", other.kind, name),
                       "Give another name"};
    }
    Item region;
    region.id = session.new_id("region");
    region.kind = "region";
    region.name = name;
    region.parent = part.id;
    region.file = "regions/" + region.id + ".yaml";
    region.state = "ok";
    return region;
}

/// From the inputs part, faces, and kind.
Outcome<geometry::NamedRegion> region_from(const Session& session, const Json& inputs, const Item& part,
                                           const Selectable& shape) {
    if (part.kind != "part") return Problem{"E-INPUT", part.name + " is not a part", "Choose a part"};
    const auto kind = geometry::read_region_kind(text_of(inputs, "kind"));
    if (!kind) return kind.problem();
    if (kind.value() == RegionKind::kVolume && shape.tets.empty()) {
        return Problem{"E-MESH", part.name + " has no mesh, so it has no volume to choose from",
                       "Mesh it first"};
    }
    const auto outline = shape_of(session, part);
    if (!outline) return outline.problem();
    auto rules = rules_of(inputs.at("faces"), shape, outline.value().points);
    if (!rules) return rules.problem();
    return geometry::make_region(text_of(inputs, "name"), kind.value(), std::move(rules.value()), shape);
}

Outcome<Result> name_region(Session& session, const Json& inputs, Progress&) {
    const auto part = session.find(text_of(inputs, "part"));
    if (!part) return part.problem();
    if (part.value().kind != "part") {
        return Problem{"E-INPUT", part.value().name + " is not a part", "Choose a part"};
    }
    auto item = item_for(session, text_of(inputs, "name"), part.value());
    if (!item) return item.problem();
    const auto shape = shape_to_select(session, part.value());
    if (!shape) return shape.problem();
    const auto made = region_from(session, inputs, part.value(), shape.value());
    if (!made) return made.problem();
    const auto& region = made.value();
    const geometry::Matched found{
        geometry::select_by_rule(shape.value(), region.kind, region.rules), 1.0, {}};
    if (found.chosen.empty()) {
        return Problem{"E-INPUT", std::format("These rules choose no {}", name_of(region.kind)),
                       "Look at the directions and distances. Places are in the coordinates of the part"};
    }
    item.value().settings = facts(shape.value(), region.kind, found);
    if (const auto done = session.write_text(item.value().file, yaml::write(as_json(region))); !done) {
        return done;
    }
    if (const auto done = session.put(item.value()); !done) return done;
    Result result{item.value().settings, {}};
    result.value["item"] = item.value().id;
    return result;
}

Outcome<Result> measure_region(Session& session, const Json& inputs, Progress&) {
    const bool named = inputs.contains("region");
    if (named == inputs.contains("faces") || named == inputs.contains("part")) {
        return Problem{"E-INPUT", "Give a region, or a part and faces",
                       "Not both, and not only one of the last two"};
    }
    const auto item = session.find(text_of(inputs, named ? "region" : "part"));
    if (!item) return item.problem();
    const auto part = named ? session.find(item.value().parent) : item;
    if (!part) return part.problem();
    const auto shape = shape_to_select(session, part.value());
    if (!shape) return shape.problem();
    const auto region =
        named ? region_of(session, item.value()) : region_from(session, inputs, part.value(), shape.value());
    if (!region) return region.problem();
    const auto found = find_region(region.value(), shape.value());
    Result result{facts(shape.value(), region.value().kind, found), {}};
    Point low{1e300, 1e300, 1e300}, high{-1e300, -1e300, -1e300};
    for (const auto& piece : patch_of(shape.value(), region.value().kind, found.chosen).pieces) {
        for (const auto& point : piece) {
            for (std::size_t i = 0; i < 3; ++i) {
                low[i] = std::min(low[i], point[i]);
                high[i] = std::max(high[i], point[i]);
            }
        }
    }
    if (!found.chosen.empty()) result.value.update({{"low_m", low}, {"high_m", high}});
    if (inputs.value("corners", false)) {
        const auto patch = patch_of(shape.value(), region.value().kind, found.chosen);
        const auto content = as_json(geometry::NamedRegion{"", patch.kind, {}, patch});
        result.value["corners_m"] = content.value("corners_m", Json::array());
    }
    if (auto problem = judge(item.value().name, found)) result.warnings.push_back(std::move(*problem));
    return result;
}

}  // namespace

Outcome<Selectable> shape_to_select(const Session& session, const Item& part) {
    const Item* best = nullptr;
    const auto items = session.items();
    for (const auto& item : items) {
        const bool fits = item.state == "ok" || item.state == "warning";
        if (item.kind == "mesh" && item.parent == part.id && fits) best = &item;
    }
    return shape_of(session, best != nullptr ? *best : part);
}

Outcome<geometry::NamedRegion> region_of(const Session& session, const Item& region) {
    if (region.kind != "region") {
        return Problem{"E-INPUT", std::format("{} is a {}, not a region", region.name, region.kind),
                       "Choose a region"};
    }
    const auto text = session.text(region.file);
    if (!text) return text.problem();
    const auto content = yaml::read(text.value(), region.file);
    if (!content) return content.problem();
    return geometry::read_region(content.value());
}

Outcome<std::vector<geometry::SelectRule>> rules_of(const Json& rules, const Selectable& shape,
                                                    const std::vector<Point>& outline) {
    Json list = rules;
    if (list.is_string() && !list.get_ref<const std::string&>().empty() &&
        std::string_view("[{").find(list.get_ref<const std::string&>().front()) != std::string_view::npos) {
        const auto read = yaml::read(list.get<std::string>(), "The rules");
        if (!read) return read.problem();
        list = read.value();
    }
    if (!list.is_array()) list = Json::array({list});
    std::vector<geometry::SelectRule> all;
    for (const auto& one : list) {
        auto rule = rule_of(one, shape, outline);
        if (!rule) return rule.problem();
        all.push_back(std::move(rule.value()));
    }
    if (all.empty()) return Problem{"E-INPUT", "There is no rule", "Give at least one, such as {by: all}"};
    return all;
}

std::vector<Problem> lost_regions(const Session& session, const Item& mesh) {
    std::vector<Problem> lost;
    std::optional<Selectable> shape;
    for (const auto& item : session.items()) {
        if (item.kind != "region" || item.parent != mesh.parent) continue;
        const auto region = region_of(session, item);
        if (!region) {
            lost.push_back(region.problem());
            continue;
        }
        if (!shape) {
            const auto read = shape_of(session, mesh);
            if (!read) return {read.problem()};
            shape = read.value();
        }
        if (auto problem = judge(item.name, find_region(region.value(), *shape))) {
            lost.push_back(std::move(*problem));
        }
    }
    return lost;
}

}  // namespace commands

void add_region_commands() {
    using namespace commands;
    InputInfo kind{"kind", "choice", "What it is made of", false, "faces", {"faces", "points", "volume"}};
    add_command(
        {.name = "NameRegion",
         .group = "Repair and mesh",
         .label = "Name region",
         .help = "Gives faces, points, or a volume of a part a name. The name stays when the part is meshed "
                 "again.",
         .inputs = {{"part", "item", "The part"},
                    {"name", "text", "A name of your own. An old one of this part is chosen again"},
                    {"faces", "any",
                     "Rules, such as {by: side, direction: [0, 0, 1], angle: 20 deg}. Others are all, plane, "
                     "along, box, ball, grow, patch, and place. take_away: true removes what a rule finds"},
                    kind},
         .changes_project = true,
         .command_line = "matrix region add PART NAME RULES",
         .python = "part.name_region(name, rules)"},
        name_region);
    add_command({.name = "MeasureRegion",
                 .group = "Repair and mesh",
                 .label = "Measure region",
                 .help = "Finds a region on the newest mesh of its part, with its size and place.",
                 .inputs = {{"region", "item", "The region", false},
                            {"part", "item", "Or a part, for faces without a name yet", false},
                            {"faces", "any", "Rules, as for NameRegion", false},
                            kind,
                            {"corners", "flag", "Gives the corners of each piece too", false, false}},
                 .command_line = "matrix region show REGION",
                 .python = "region.measure()"},
                measure_region);
}

}  // namespace matrix
