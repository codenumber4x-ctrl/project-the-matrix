#include "adapters/catalogue/catalogue.hpp"

#include <algorithm>
#include <cctype>
#include <format>
#include <map>
#include <mutex>
#include <set>
#include <sstream>

#include "core/commands/closest.hpp"
#include "core/files/atomic_write.hpp"
#include "core/files/yaml.hpp"

namespace matrix::adapters {
namespace {

namespace fs = std::filesystem;

std::string small(std::string text) {
    std::ranges::transform(text, text.begin(),
                           [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return text;
}

std::string text_of(const Json& object, const char* field) {
    const auto found = object.find(field);
    return found != object.end() && found->is_string() ? found->get<std::string>() : "";
}

std::string full_name(const Json& feature) {
    return text_of(feature, "kind") + "/" + text_of(feature, "name");
}

bool goes_by(const Json& entry, const std::string& name) {
    return text_of(entry, "name") == name || text_of(entry, "also") == name;
}

std::vector<std::string> names_of(const Json& entries) {
    std::vector<std::string> names;
    for (const auto& entry : entries) names.push_back(text_of(entry, "name"));
    return names;
}

/// Changes when the program or its own list of features changes.
Outcome<std::string> stamp_of(const Adapter& tool) {
    const auto path = tool.program();
    if (!path) return path.problem();
    std::string stamp = path.value().string();
    for (const auto& file : {path.value(), path.value().parent_path().parent_path() / "catalogue.json"}) {
        std::error_code missing;
        const auto time = fs::last_write_time(file, missing);
        if (!missing) stamp += std::format("|{}", time.time_since_epoch().count());
    }
    return stamp;
}

std::optional<Catalogue> read_kept(const fs::path& file, const std::string& stamp) {
    const auto text = files::read_all(file);
    if (!text) return std::nullopt;
    Json kept = Json::parse(text.value(), nullptr, false);
    if (!kept.is_object() || text_of(kept, "stamp") != stamp || !kept.contains("features"))
        return std::nullopt;
    Catalogue all{.tool = text_of(kept, "tool"), .version = text_of(kept, "version"), .features = {}};
    for (auto& feature : kept["features"]) all.features.push_back(std::move(feature));
    return all;
}

Json read_labels() {
    const auto text = files::read_all(fs::path(MATRIX_ADAPTERS_FOLDER) / "catalogue" / "labels.yaml");
    if (!text) return Json::object();
    auto labels = yaml::read(text.value(), "labels.yaml");
    return labels && labels.value().is_object() ? std::move(labels.value()) : Json::object();
}

}  // namespace

Outcome<KnownCatalogue> catalogue_of(const Adapter& tool) {
    static std::mutex one_at_a_time;
    static std::map<std::string, std::pair<std::string, KnownCatalogue>> known;
    const std::scoped_lock lock(one_at_a_time);
    const auto stamp = stamp_of(tool);
    if (!stamp) return stamp.problem();
    const auto& name = tool.card().name;
    if (const auto found = known.find(name); found != known.end() && found->second.first == stamp.value()) {
        return found->second.second;
    }
    const auto file = cache_folder() / "catalogue" / (name + ".json");
    auto all = read_kept(file, stamp.value());
    if (!all) {
        auto asked = tool.describe();
        if (!asked) return asked.problem();
        all = std::move(asked.value());
        const Json kept{{"stamp", stamp.value()},
                        {"tool", all->tool},
                        {"version", all->version},
                        {"features", all->features}};
        std::error_code ignored;
        fs::create_directories(file.parent_path(), ignored);
        // Without a place to keep it, it is only asked for again next time.
        static_cast<void>(files::write_safely(file, kept.dump()));
    }
    auto shared = std::make_shared<const Catalogue>(std::move(*all));
    known[name] = {stamp.value(), shared};
    return KnownCatalogue(shared);
}

Outcome<Json> find_feature(const Catalogue& catalogue, const std::string& name) {
    std::vector<const Json*> found;
    for (const auto& feature : catalogue.features) {
        if (goes_by(feature, name) || full_name(feature) == name) found.push_back(&feature);
    }
    if (found.empty()) {
        return Problem{"E-NOTFOUND",
                       std::format("{} has no {}{}", catalogue.tool, name,
                                   did_you_mean(name, names_of(catalogue.features))),
                       std::format("Search with: matrix tool search {}", name)};
    }
    // Several with one full name differ only in the part of the tool that they belong to, such as fluid.
    if (std::ranges::any_of(found,
                            [&](const Json* one) { return full_name(*one) != full_name(*found[0]); })) {
        std::string kinds;
        for (const auto* one : found) {
            if (kinds.find(full_name(*one)) == std::string::npos)
                kinds += (kinds.empty() ? "" : ", ") + full_name(*one);
        }
        return Problem{"E-INPUT", std::format("{} has more than one {}", catalogue.tool, name),
                       std::format("Say which: {}", kinds)};
    }
    return *found[0];
}

Outcome<FoundSetting> find_setting(const Catalogue& catalogue, const std::string& name) {
    const auto dot = name.rfind('.');
    if (dot == std::string::npos || dot == 0 || dot + 1 == name.size()) {
        return Problem{"E-INPUT", std::format("{} does not name a setting", name),
                       "Write it as FEATURE.SETTING, such as solver/solid.dtol"};
    }
    const std::string wanted = name.substr(dot + 1);
    // Of several features with this name, only those with the setting can be meant.
    std::vector<const Json*> found;
    for (const auto& feature : catalogue.features) {
        const auto owner = name.substr(0, dot);
        if (!goes_by(feature, owner) && full_name(feature) != owner) continue;
        if (std::ranges::any_of(feature["settings"], [&](const Json& one) { return goes_by(one, wanted); })) {
            found.push_back(&feature);
        }
    }
    if (found.empty()) {
        const auto feature = find_feature(catalogue, name.substr(0, dot));
        if (!feature) return feature.problem();
        return Problem{
            "E-NOTFOUND",
            std::format("{} has no setting {}{}", name.substr(0, dot), wanted,
                        did_you_mean(wanted, names_of(feature.value()["settings"]))),
            std::format("See all with: matrix tool describe {} {}", catalogue.tool, name.substr(0, dot))};
    }
    for (const auto* one : found) {
        if (full_name(*one) == full_name(*found[0])) continue;
        return Problem{
            "E-INPUT", std::format("More than one {} has the setting {}", name.substr(0, dot), wanted),
            std::format("Say which: {}.{} or {}.{}", full_name(*found[0]), wanted, full_name(*one), wanted)};
    }
    for (const auto& one : (*found[0])["settings"]) {
        if (goes_by(one, wanted)) {
            return FoundSetting{*found[0], one, full_name(*found[0]) + "." + text_of(one, "name")};
        }
    }
    return Problem{"E-NOTFOUND", "The setting is gone", "Try again"};
}

Json list_features(const std::vector<KnownCatalogue>& catalogues, const Search& search) {
    std::vector<std::string> words;
    std::istringstream all(small(search.words));
    for (std::string word; all >> word;) words.push_back(word);

    std::vector<std::pair<int, Json>> found;
    for (const auto& catalogue : catalogues) {
        for (const auto& feature : catalogue->features) {
            if (!search.kind.empty() && text_of(feature, "kind") != search.kind) continue;
            const std::string name = small(text_of(feature, "name") + " " + text_of(feature, "also"));
            std::string text = name + " " + small(text_of(feature, "kind") + " " + text_of(feature, "help"));
            const std::size_t of_feature = text.size();
            for (const auto& setting : feature["settings"]) {
                text += " " + small(text_of(setting, "name") + " " + text_of(setting, "help"));
            }
            // Names first, then what it is for, then its settings
            int place = 0;
            for (const auto& word : words) {
                const auto at = text.find(word);
                if (at == std::string::npos) {
                    place = -1;
                    break;
                }
                place = std::max(place, at < name.size() ? 0 : at < of_feature ? 1 : 2);
            }
            if (place < 0) continue;
            const auto label = label_of(catalogue->tool, feature);
            if (!search.label.empty() && label.name != search.label) continue;
            Json one{{"tool", catalogue->tool},
                     {"name", feature["name"]},
                     {"kind", feature["kind"]},
                     {"group", feature["group"]},
                     {"label", label.name},
                     {"help", text_of(feature, "help")},
                     {"settings", feature["settings"].size()}};
            if (!label.proof.empty()) one["proof"] = label.proof;
            found.emplace_back(place, std::move(one));
        }
    }
    std::ranges::stable_sort(found, {}, &std::pair<int, Json>::first);
    Json page = Json::array();
    for (std::size_t i = search.from; i < found.size() && page.size() < search.count; ++i) {
        page.push_back(std::move(found[i].second));
    }
    return {{"total", found.size()}, {"from", search.from}, {"features", page}};
}

std::optional<Problem> check_values(const Json& feature, const Json& values) {
    if (!values.is_object()) {
        return Problem{"E-INPUT", "The values have no names", "Give each value as NAME=VALUE"};
    }
    for (const auto& [name, value] : values.items()) {
        // "SliceType.Origin" belongs to a part, which the tool itself checks.
        const std::string own = name.substr(0, name.find('.'));
        const auto& settings = feature["settings"];
        const auto setting =
            std::ranges::find_if(settings, [&](const Json& one) { return goes_by(one, own); });
        if (setting == settings.end()) {
            return Problem{"E-NOTFOUND",
                           std::format("{} has no setting {}{}", text_of(feature, "name"), own,
                                       did_you_mean(own, names_of(settings))),
                           "Look in the list of its settings"};
        }
        if (own != name || !setting->contains("choices") || !value.is_string()) continue;
        const auto& choices = (*setting)["choices"];
        const bool open = !choices.empty() && choices[0].get<std::string>().starts_with("$(");
        if (open || text_of(*setting, "type") == "part") continue;
        if (std::ranges::find(choices, value) == choices.end()) {
            std::vector<std::string> known;
            for (const auto& choice : choices) known.push_back(choice.get<std::string>());
            std::string all;
            for (const auto& choice : known) all += (all.empty() ? "" : ", ") + choice;
            return Problem{"E-INPUT",
                           std::format("{} cannot be {}{}", name, value.get<std::string>(),
                                       did_you_mean(value.get<std::string>(), known)),
                           std::format("Use one of: {}", all)};
        }
    }
    return std::nullopt;
}

Outcome<Json> read_value(const Json& setting, const std::string& words) {
    const auto type = text_of(setting, "type"), name = text_of(setting, "name");
    Json value = Json::parse(words, nullptr, false);
    if (type == "flag") {
        for (const auto* yes : {"yes", "on", "true", "1"}) {
            if (words == yes) value = true;
        }
        for (const auto* no : {"no", "off", "false", "0"}) {
            if (words == no) value = false;
        }
        if (!value.is_boolean()) return Problem{"E-INPUT", name + " is on or off", "Give yes or no"};
    } else if (type == "number" || type == "whole") {
        const bool fits = type == "number" ? value.is_number() : value.is_number_integer();
        if (!fits)
            return Problem{
                "E-INPUT",
                std::format("{} is a {}{}, not \"{}\"", name, type, type == "whole" ? " number" : "", words),
                "Correct it"};
    } else if (type == "text" || type == "choice" || type == "path") {
        value = words;
    } else if (value.is_discarded() && words.find(',') != std::string::npos) {
        value = Json::parse("[" + words + "]", nullptr, false);
    }
    if (value.is_discarded() || value.is_null()) value = words;
    if (const auto wrong =
            check_values({{"name", name}, {"settings", Json::array({setting})}}, {{name, value}})) {
        return *wrong;
    }
    return value;
}

Outcome<Json> read_values(const Json& feature, Json values) {
    for (const auto& setting : feature.value("settings", Json::array())) {
        const auto type = text_of(setting, "type");
        const bool can_repeat = type == "number" || type == "whole";
        for (auto& [name, value] : values.items()) {
            if (!value.is_string() || !goes_by(setting, name)) continue;
            const std::string words = value;
            const Json list = Json::parse("[" + words + "]", nullptr, false);
            const bool is_list = can_repeat && list.is_array() && list.size() > 1;
            const auto read = is_list ? Outcome<Json>(list) : read_value(setting, words);
            if (!read) return read;
            value = read.value();
        }
    }
    return values;
}

Label label_of(const std::string& tool, const Json& feature) {
    static const Json labels = read_labels();
    const auto of_tool = labels.find(tool);
    if (of_tool == labels.end()) return {};
    const auto one = of_tool->find(full_name(feature));
    // A label without a proof does not count.
    if (one == of_tool->end() || text_of(*one, "proof").empty()) return {};
    return {text_of(*one, "label"), text_of(*one, "proof")};
}

Outcome<std::vector<std::string>> compare_with_tool(const Adapter& tool) {
    const auto kept = catalogue_of(tool);
    if (!kept) return kept.problem();
    const auto asked = tool.describe();
    if (!asked) return asked.problem();
    const auto all_names = [](const Catalogue& catalogue) {
        std::set<std::string> names;
        for (const auto& feature : catalogue.features) {
            const auto name = text_of(feature, "group") + "/" + full_name(feature);
            names.insert(name);
            for (const auto& setting : feature["settings"])
                names.insert(name + "." + text_of(setting, "name"));
        }
        return names;
    };
    std::vector<std::string> different;
    std::ranges::set_symmetric_difference(all_names(*kept.value()), all_names(asked.value()),
                                          std::back_inserter(different));
    return different;
}

}  // namespace matrix::adapters
