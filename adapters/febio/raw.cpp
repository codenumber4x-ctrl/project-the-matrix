#include "adapters/febio/raw.hpp"

#include <algorithm>
#include <format>

#include "adapters/catalogue/catalogue.hpp"
#include "adapters/febio/adapter.hpp"
#include "adapters/febio/raw_section.hpp"

namespace matrix::febio {
namespace {

using adapters::Catalogue;
/// `inside` is true below a single feature, where each name stands once unless the user gives several.
void merge(Element& old, Element changes, bool inside) {
    const auto same_tag = [&](const std::string& tag) {
        return std::ranges::count(changes.children, tag, &Element::tag);
    };
    for (auto& [name, value] : changes.attributes) old.attributes[name] = std::move(value);
    if (!changes.text.empty() ||
        (changes.children.empty() && !old.children.empty() && !changes.attributes.empty())) {
        old.text = std::move(changes.text);
        old.children.clear();
    }
    for (auto& change : changes.children) {
        const auto match = std::ranges::find_if(old.children, [&](const Element& one) {
            if (one.tag != change.tag) return false;
            for (const auto* key : {"id", "name"}) {
                if (const auto wanted = change.attribute(key); !wanted.empty())
                    return one.attribute(key) == wanted;
            }
            return inside && same_tag(change.tag) == 1;
        });
        if (match == old.children.end()) {
            old.children.push_back(std::move(change));
            continue;
        }
        const auto type = change.attribute("type");
        if (!type.empty() && type != match->attribute("type")) {
            // Another feature takes this place, under the same ID and name, so that references stay good.
            for (const auto& [name, value] : match->attributes) change.attributes.try_emplace(name, value);
            *match = std::move(change);
        } else {
            merge(*match, std::move(change), true);
        }
    }
}

/// Where a section is in the text of a file: from its "<" to after its last ">". Our own files have no
/// comments, and each section starts a line.
struct Place {
    std::size_t start = std::string::npos;
    std::size_t end = 0;
};
Place find_section(const std::string& feb, const std::string& name) {
    Place place;
    for (const auto* after : {">", " ", "/>"}) {
        place.start = feb.find("\n<" + name + after);
        if (place.start != std::string::npos) break;
    }
    if (place.start == std::string::npos) return {};
    ++place.start;
    const auto first_end = feb.find('>', place.start);
    const std::string close = "</" + name + ">";
    place.end = feb[first_end - 1] == '/' ? first_end + 1 : feb.find(close, place.start) + close.size();
    return place;
}

/// Before the first section that must come later
std::size_t place_for(const std::string& feb, const std::string& name) {
    for (auto later = std::ranges::find(section_names(), name) + 1; later != section_names().end(); ++later) {
        if (const auto place = find_section(feb, *later); place.start != std::string::npos)
            return place.start;
    }
    return feb.find("</febio_spec>");
}

template <class Change>
Outcome<std::string> change_section(std::string feb, const std::string& name, Change change) {
    const auto place = find_section(feb, name);
    Element section{.tag = name, .attributes = {}, .text = {}, .children = {}};
    if (place.start != std::string::npos) {
        const auto read = read_element(std::string_view(feb).substr(place.start, place.end - place.start));
        if (!read) return read.problem();
        section = read.value();
    }
    change(section);
    const auto text = write_element(section);
    if (place.start == std::string::npos) {
        feb.insert(place_for(feb, name), text);
    } else {
        feb.replace(place.start, place.end - place.start, text.substr(0, text.size() - 1));
    }
    return feb;
}

std::string module_of(const std::string& feb) {
    const auto place = find_section(feb, "Module");
    if (place.start == std::string::npos) return "solid";
    const auto read = read_element(std::string_view(feb).substr(place.start, place.end - place.start));
    return read ? read.value().attribute("type") : "solid";
}

void set_everywhere(Element& element, const std::string& kind, const std::string& name,
                    const std::string& setting, const std::string& value) {
    const auto known = kind_of(element.tag);
    const bool fits = element.tag == "Control" ? kind == "analysis" : known.empty() || known == kind;
    if (element.attribute("type") == name && fits) {
        const auto old = std::ranges::find(element.children, setting, &Element::tag);
        if (old != element.children.end()) {
            old->text = value;
            old->children.clear();
        } else {
            element.children.push_back({.tag = setting, .attributes = {}, .text = value, .children = {}});
        }
    }
    for (auto& child : element.children) set_everywhere(child, kind, name, setting, value);
}

}  // namespace

Outcome<std::string> add_raw(const std::string& feb, const Json& raw, const Catalogue& catalogue) {
    if (raw.is_null() || raw.empty()) return feb;
    if (!raw.is_object()) {
        return Problem{"E-INPUT", "The raw part of the study has no sections",
                       "Give FEBio's sections by name"};
    }
    std::string text = feb;
    std::string module = module_of(feb);
    if (raw.contains("Module") && raw["Module"].is_object() && raw["Module"].contains("type")) {
        module = word(raw["Module"]["type"]);
    }
    for (const auto& [name, value] : raw.items()) {
        auto made = build_section(name, value, module, catalogue);
        if (!made) return made.problem();
        auto changed = change_section(std::move(text), name, [&](Element& section) {
            merge(section, std::move(made.value()),
                  name == "Control" || name == "Output" || name == "Module");
        });
        if (!changed) return changed.problem();
        text = std::move(changed.value());
    }
    return text;
}

std::optional<Problem> check_raw(const Json& raw) {
    const auto catalogue = adapters::catalogue_of(*make_adapter());
    if (!catalogue) return catalogue.problem();
    const auto merged = add_raw(
        "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<febio_spec version=\"4.0\">\n<Module type=\"solid\"/>\n"
        "<Control><solver type=\"solid\"/></Control>\n</febio_spec>\n",
        raw, *catalogue.value());
    return merged ? std::nullopt : std::optional(merged.problem());
}

Outcome<std::string> add_settings(const std::string& feb, const Json& settings, const Catalogue& catalogue) {
    std::string text = feb;
    if (settings.is_null()) return text;
    const std::string module = module_of(feb);
    for (const auto& [name, value] : settings.items()) {
        const auto found = adapters::find_setting(catalogue, name);
        if (!found) return found.problem();
        const auto kind = found.value().feature["kind"].get<std::string>();
        const auto type = found.value().feature["name"].get<std::string>();
        const auto setting = found.value().setting["name"].get<std::string>();
        for (const auto& section_name : section_names()) {
            if (is_free(section_name) || find_section(text, section_name).start == std::string::npos)
                continue;
            auto changed = change_section(std::move(text), section_name, [&](Element& section) {
                if (section_name == "Control") section.attributes["type"] = module;
                set_everywhere(section, kind, type, setting, word(value));
                if (section_name == "Control") section.attributes.erase("type");
            });
            if (!changed) return changed.problem();
            text = std::move(changed.value());
        }
    }
    return text;
}

}  // namespace matrix::febio
