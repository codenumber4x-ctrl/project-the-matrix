#include <algorithm>
#include <cctype>
#include <charconv>
#include <format>
#include <iterator>

#include "core/files/contains.hpp"
#include "core/project/model.hpp"
#include "core/units/expression.hpp"

namespace matrix::project {
namespace {

const std::string kReady = "ok";

std::string text_of(const Json& fields, const char* name) {
    const auto found = fields.find(name);
    if (found == fields.end() || found->is_null()) return {};
    return found->is_string() ? found->get<std::string>() : found->dump();
}

Entry entry_from(const Json& fields, std::string text) {
    Entry entry{.item = {}, .unknown = fields, .sha256 = text_of(fields, "sha256"), .text = std::move(text)};
    Item& item = entry.item;
    item.id = text_of(fields, "id");
    item.kind = text_of(fields, "kind");
    item.name = text_of(fields, "name");
    item.parent = text_of(fields, "parent");
    item.file = text_of(fields, "file");
    item.state = text_of(fields, "state");
    if (item.state.empty()) item.state = kReady;
    item.note = text_of(fields, "note");
    item.suppressed = fields.contains("suppressed") && fields["suppressed"] == true;
    if (fields.contains("tags"))
        for_each_text(fields["tags"], [&](const auto& tag) { item.tags.push_back(tag); });
    if (fields.contains("settings") && fields["settings"].is_object()) item.settings = fields["settings"];
    for (const char* known : {"id", "kind", "name", "parent", "file", "sha256", "state", "note", "suppressed",
                              "tags", "settings"}) {
        entry.unknown.erase(known);
    }
    return entry;
}

/// Fields that say nothing are left out, so that the file stays short.
std::string text_for(const Entry& entry, const std::string& indent) {
    const Item& item = entry.item;
    Json fields = {{"id", item.id}, {"kind", item.kind}, {"name", item.name}};
    if (!item.parent.empty()) fields["parent"] = item.parent;
    if (!item.file.empty()) fields["file"] = item.file;
    if (!entry.sha256.empty()) fields["sha256"] = entry.sha256;
    if (item.state != kReady) fields["state"] = item.state;
    if (!item.note.empty()) fields["note"] = item.note;
    if (item.suppressed) fields["suppressed"] = true;
    if (!item.tags.empty()) fields["tags"] = item.tags;
    if (!item.settings.empty()) fields["settings"] = item.settings;
    for (const auto& [name, value] : entry.unknown.items()) fields[name] = value;
    return yaml::write(Json::array({fields}), static_cast<int>(indent.size()));
}

/// Splits part-12. Zero if it is not of this kind.
long number_of(const std::string& id, const std::string& kind) {
    if (!id.starts_with(kind + "-")) return 0;
    long number = 0;
    std::from_chars(id.data() + kind.size() + 1, id.data() + id.size(), number);
    return number;
}

Problem unreadable(const std::string& text) {
    return {"E-FORMAT", text, "Correct this line, or open an automatic save"};
}

std::optional<Problem> find_mistake(const Json& root) {
    if (!root.is_object()) return unreadable(kProjectFile + " does not hold a project");
    if (!root.contains("items") || root["items"].is_null()) return std::nullopt;
    if (!root["items"].is_array()) return unreadable(kProjectFile + ": items is not a list");
    std::set<std::string> known;
    for (const auto& entry : root["items"]) {
        if (!entry.is_object() || text_of(entry, "id").empty() || text_of(entry, "kind").empty()) {
            return unreadable(
                std::format("{}: item {} has no id or no kind", kProjectFile, known.size() + 1));
        }
        const auto [id, is_new] = known.insert(text_of(entry, "id"));
        if (!is_new) return unreadable(std::format("{}: two items have the id {}", kProjectFile, *id));
    }
    return std::nullopt;
}

}  // namespace

Outcome<Model> Model::read(const Texts& files) {
    const auto found = files.find(kProjectFile);
    if (found == files.end()) return unreadable("There is no " + kProjectFile);
    const std::string& text = found->second;
    auto root = yaml::read(text, kProjectFile);
    if (!root) return unreadable(root.problem().text);
    if (const auto mistake = find_mistake(root.value())) return *mistake;

    Model model;
    const auto place = yaml::find_list(text, "items");
    const Json items = root.value().value("items", Json());
    model.settings_ = std::move(root.value());
    model.settings_.erase("items");
    model.head_ = text.substr(0, place.field);
    model.tail_ = text.substr(place.end);
    model.items_line_ = "items:\n";
    model.as_read_ = std::make_shared<const std::string>(text);
    if (place.entries.size() == items.size() && !items.empty()) {
        model.items_line_ = text.substr(place.field, place.entries.front() - place.field);
        model.indent_ = std::string(text.find('-', place.entries.front()) - place.entries.front(), ' ');
        for (std::size_t i = 0; i < items.size(); ++i) {
            const auto end = i + 1 < items.size() ? place.entries[i + 1] : place.end;
            std::string lines = text.substr(place.entries[i], end - place.entries[i]);
            if (!lines.ends_with('\n')) lines += '\n';
            model.entries_.push_back(std::make_shared<Entry>(entry_from(items[i], std::move(lines))));
        }
    } else {  // written on one line. It gets lines of its own
        for (const auto& fields : items) {
            auto entry = entry_from(fields, {});
            entry.text = text_for(entry, model.indent_);
            model.entries_.push_back(std::make_shared<Entry>(std::move(entry)));
        }
    }
    for (const auto& [name, content] : files) {
        if (name != kProjectFile) model.set_text(name, content);
    }
    return model;
}

std::string Model::project_text() const {
    if (as_read_) return *as_read_;
    std::string text = head_;
    if (!entries_.empty()) {
        if (!text.empty() && !text.ends_with('\n')) text += '\n';
        text += items_line_;
        for (const auto& entry : entries_) text += entry->text;
    }
    return text + tail_;
}

Texts Model::files() const {
    Texts files{{kProjectFile, project_text()}};
    for (const auto& [name, text] : texts_) files.emplace(name, *text);
    return files;
}

const std::string* Model::text(const std::string& file) const {
    const auto found = texts_.find(file);
    return found == texts_.end() ? nullptr : found->second.get();
}

void Model::set_text(const std::string& file, const std::string& text) {
    texts_[file] = std::make_shared<const std::string>(text);
}

Outcome<Model> Model::with_setting(const yaml::Path& path, const std::optional<Json>& value) const {
    // The user may have moved fields to the end of the file.
    const auto below = yaml::read(tail_, kProjectFile);
    const bool in_tail = below && !path.empty() && yaml::find(below.value(), {path.front()}) != nullptr;
    const std::string& old = in_tail ? tail_ : head_;
    auto text = value ? yaml::set(old, path, *value) : yaml::remove(old, path);
    if (!text) return text.problem();
    Model changed = *this;
    (in_tail ? changed.tail_ : changed.head_) = std::move(text.value());
    changed.as_read_.reset();
    auto settings = yaml::read(changed.head_ + changed.tail_, kProjectFile);
    if (!settings) return settings.problem();
    changed.settings_ = settings.value().is_null() ? Json::object() : std::move(settings.value());
    return changed;
}

const Entry* Model::find(const std::string& id) const {
    const auto found =
        std::ranges::find_if(entries_, [&](const auto& entry) { return entry->item.id == id; });
    return found == entries_.end() ? nullptr : found->get();
}

const Entry* Model::with_file(const std::string& file) const {
    const auto found =
        std::ranges::find_if(entries_, [&](const auto& entry) { return entry->item.file == file; });
    return found == entries_.end() ? nullptr : found->get();
}

void Model::put(Item item, const std::string& sha256) {
    Entry entry{.item = std::move(item), .unknown = Json::object(), .sha256 = sha256, .text = {}};
    if (entry.item.state.empty()) entry.item.state = kReady;
    const auto place =
        std::ranges::find_if(entries_, [&](const auto& old) { return old->item.id == entry.item.id; });
    if (place != entries_.end()) entry.unknown = (*place)->unknown;
    entry.text = text_for(entry, indent_);
    if (place != entries_.end() && text_for(**place, indent_) == entry.text) return;
    as_read_.reset();
    if (place == entries_.end()) {
        entries_.push_back(std::make_shared<Entry>(std::move(entry)));
    } else {
        *place = std::make_shared<Entry>(std::move(entry));
    }
}

void Model::remove(const std::string& id) {
    if (std::erase_if(entries_, [&](const auto& entry) { return entry->item.id == id; }) > 0)
        as_read_.reset();
}

long Model::counted(const std::string& kind) const {
    long highest = 0;
    if (const Json* written = yaml::find(settings_, {"counted", kind});
        written && written->is_number_integer()) {
        highest = written->get<long>();
    }
    for (const auto& entry : entries_) highest = std::max(highest, number_of(entry->item.id, kind));
    return highest;
}

void Model::count_ids() {
    std::map<std::string, long> highest;
    for (const auto& entry : entries_) {
        const auto number = number_of(entry->item.id, entry->item.kind);
        highest[entry->item.kind] = std::max(highest[entry->item.kind], number);
    }
    for (const auto& [kind, number] : highest) {
        const Json* written = yaml::find(settings_, {"counted", kind});
        if (number == 0 || (written && written->is_number_integer() && written->get<long>() >= number))
            continue;
        // Without this line everything still works, only a deleted ID could come back.
        if (auto changed = with_setting({"counted", kind}, Json(number))) *this = std::move(changed.value());
    }
}

std::string file_name_for(const std::string& name) {
    std::string result;
    for (const char c : name) {
        const auto letter = static_cast<unsigned char>(c);
        const bool allowed = std::isalnum(letter) || letter >= 0x80 || c == '-' || c == '.' || c == '_';
        if (allowed && !(result.empty() && c == '.')) {
            result += c;
        } else if (!result.empty() && result.back() != '_') {
            result += '_';
        }
    }
    while (result.ends_with('_')) result.pop_back();
    return result.empty() ? "item" : result;
}

namespace {

/// All that an item refers to by ID, name, or name.region, and every formula in it.
struct Mentions {
    std::set<std::string> names;
    std::set<std::string> parameters;
};

Json content_of(const Model& model, const Entry& entry) {
    const std::string* text = model.text(entry.item.file);
    if (text == nullptr) return nullptr;
    auto content = yaml::read(*text, entry.item.file);
    return content ? std::move(content.value()) : Json();
}

Mentions mentions_of(const Model& model, const Entry& entry) {
    Mentions found;
    if (!entry.item.parent.empty()) found.names.insert(entry.item.parent);
    const bool speaks_of_others = entry.item.kind != "material";
    const auto note = [&](const std::string& text) {
        if (speaks_of_others) {
            found.names.insert(text);
            found.names.insert(text.substr(0, text.find('.')));
        }
        for (auto& name : units::names_in(text)) found.parameters.insert(std::move(name));
    };
    for_each_text(entry.item.settings, note);
    for_each_text(content_of(model, entry), note);
    return found;
}

/// The parameters that changed, and those whose formula uses one of them.
std::set<std::string> with_users(const Json& parameters, std::set<std::string> names) {
    for (bool grown = true; grown;) {
        grown = false;
        for (const auto& [name, fields] : parameters.items()) {
            if (names.contains(name) || !fields.is_object() || !fields.contains("value")) continue;
            for_each_text(fields["value"], [&](const std::string& text) {
                for (const auto& used : units::names_in(text)) {
                    if (names.contains(used)) grown = names.insert(name).second || grown;
                }
            });
        }
    }
    return names;
}

const Json& parameters_of(const Model& model) {
    static const Json none = Json::object();
    const Json* found = yaml::find(model.settings(), {"parameters"});
    return found && found->is_object() ? *found : none;
}

std::set<std::string> changed_parameters(const Model& before, const Model& after) {
    std::set<std::string> names;
    const Json &old = parameters_of(before), &now = parameters_of(after);
    const auto value = [](const Json& all, const std::string& name) {
        const Json* found = yaml::find(all, {name, "value"});
        return found ? *found : Json();
    };
    for (const Json* side : {&old, &now}) {
        for (const auto& [name, unused] : side->items()) {
            if (value(old, name) != value(now, name)) names.insert(name);
        }
    }
    return with_users(now, std::move(names));
}

/// Of a part, only what decides its shape. The material does not change a mesh.
bool shape_differs(const Entry& a, const Entry& b) {
    const auto shape = [](const Entry& entry) {
        Json settings = entry.item.settings;
        settings.erase("material");
        return Json{entry.item.file, entry.sha256, settings};
    };
    return shape(a) != shape(b);
}

/// What changed. The name decides what the note says.
struct Origins {
    std::map<std::string, std::string> all;     // by ID and by name, with the name to show
    std::map<std::string, std::string> shapes;  // by ID
    void add(const Entry& entry) {
        all.emplace(entry.item.id, entry.item.name);
        if (entry.item.kind != "mesh") all.emplace(entry.item.name, entry.item.name);
    }
};

Origins find_origins(const Model& before, const Model& after) {
    Origins origins;
    const auto parameters = changed_parameters(before, after);
    for (const auto& old : before.entries()) {
        const Item& item = old->item;
        if (is_result(item.kind) || item.kind == "view") continue;
        const Entry* now = after.find(item.id);
        if (now == nullptr) {
            origins.add(*old);
            continue;
        }
        const bool shape = now != old.get() && shape_differs(*old, *now);
        bool differs = now != old.get() && (shape || item.settings != now->item.settings ||
                                            item.suppressed != now->item.suppressed);
        if (before.text(item.file) != after.text(now->item.file)) {
            Json was = content_of(before, *old), is = content_of(after, *now);
            for (Json* content : {&was, &is}) {
                if (!content->is_object()) continue;
                // Words for people. They do not change a result.
                for (const char* field : {"study", "name", "description"}) content->erase(field);
            }
            differs = differs || was != is;
        }
        bool by_parameter = false;
        if (!parameters.empty()) {
            const auto used = mentions_of(after, *now).parameters;
            by_parameter =
                std::ranges::any_of(used, [&](const auto& name) { return parameters.contains(name); });
        }
        if (!differs && !by_parameter) continue;
        origins.add(*now);
        if (item.kind == "part" && (shape || by_parameter)) origins.shapes.emplace(item.id, now->item.name);
        if (item.kind == "mesh") origins.all.emplace(item.parent, now->item.name);
    }
    return origins;
}

}  // namespace

void mark_out_of_date(const Model& before, Model& after, const std::set<std::string>& spared) {
    Origins origins = find_origins(before, after);
    if (origins.all.empty()) return;
    std::map<std::string, Mentions> mentions;
    for (const auto& entry : after.entries()) mentions.emplace(entry->item.id, mentions_of(after, *entry));
    // A run was made from a study, the study speaks of a part, and the part has a material.
    std::map<std::string, std::string> cause;
    for (bool grown = true; grown;) {
        grown = false;
        for (const auto& entry : after.entries()) {
            const Item& item = entry->item;
            if (cause.contains(item.id)) continue;
            for (const auto& name : mentions.at(item.id).names) {
                const auto origin = origins.all.find(name);
                if (origin == origins.all.end()) continue;
                cause.emplace(item.id, origin->second);
                if (item.kind != "mesh" && !is_result(item.kind)) {
                    const std::string shown = origin->second;
                    origins.all.emplace(item.id, shown);
                    origins.all.emplace(item.name, shown);
                }
                grown = true;
                break;
            }
        }
    }
    std::vector<Item> outdated;
    for (const auto& entry : after.entries()) {
        const Item& item = entry->item;
        if (spared.contains(item.id) || (item.state != "ok" && item.state != "warning")) continue;
        const auto& causes = item.kind == "mesh" ? origins.shapes : cause;
        const auto found = causes.find(item.kind == "mesh" ? item.parent : item.id);
        if ((item.kind != "mesh" && !is_result(item.kind)) || found == causes.end()) continue;
        outdated.push_back(item);
        outdated.back().state = "out_of_date";
        outdated.back().note = std::format("{} was changed after this was made", found->second);
    }
    for (auto& item : outdated) {
        const std::string sha256 = after.find(item.id)->sha256;
        after.put(std::move(item), sha256);
    }
}

std::vector<std::string> where_used(const Model& model, const std::string& parameter) {
    const auto names = with_users(parameters_of(model), {parameter});
    std::vector<std::string> ids;
    for (const auto& entry : model.entries()) {
        const auto used = mentions_of(model, *entry).parameters;
        if (std::ranges::any_of(used, [&](const auto& name) { return names.contains(name); })) {
            ids.push_back(entry->item.id);
        }
    }
    return ids;
}

std::vector<std::string> mentioned_by(const Model& model, const Item& item) {
    std::vector<std::string> ids;
    for (const auto& entry : model.entries()) {
        if (entry->item.id == item.id || entry->item.parent == item.id) continue;
        const auto names = mentions_of(model, *entry).names;
        if (names.contains(item.id) || names.contains(item.name)) ids.push_back(entry->item.id);
    }
    return ids;
}

Needs needs_of(const Model& model, const Item& item) {
    Needs needs;
    std::vector<std::string> open{item.id};
    for (std::size_t i = 0; i < open.size(); ++i) {
        const auto found = mentions_of(model, *model.find(open[i]));
        needs.parameters.insert(found.parameters.begin(), found.parameters.end());
        for (const auto& entry : model.entries()) {
            const auto& kind = entry->item.kind;
            if (kind == "study" || kind == "mesh" || kind == "view" || is_result(kind)) continue;
            const bool named = found.names.contains(entry->item.id) || found.names.contains(entry->item.name);
            if (named && !holds(open, entry->item.id)) open.push_back(entry->item.id);
        }
    }
    needs.items.assign(open.begin() + 1, open.end());
    const Json& parameters = parameters_of(model);
    std::vector<std::string> formulas(needs.parameters.begin(), needs.parameters.end());
    needs.parameters.clear();
    for (std::size_t i = 0; i < formulas.size(); ++i) {
        const Json* value = yaml::find(parameters, {formulas[i], "value"});
        if (value == nullptr || !needs.parameters.insert(formulas[i]).second) continue;
        for_each_text(*value, [&](const std::string& text) {
            for (auto& name : units::names_in(text)) formulas.push_back(std::move(name));
        });
    }
    return needs;
}

namespace {

/// Below these fields, a name means an item.
void find_names(const Json& data, bool below, const yaml::Path& path, const std::string& name,
                std::vector<std::pair<yaml::Path, std::string>>& found) {
    static const std::set<std::string> fields{"part",     "parts",     "region",  "regions", "where",
                                              "material", "materials", "devices", "fibres",  "of",
                                              "on",       "a",         "b",       "look"};
    if (data.is_string() && below) {
        const auto& text = data.get_ref<const std::string&>();
        if (text == name || text.starts_with(name + ".")) found.emplace_back(path, text);
    }
    std::size_t place = 0;
    for (const auto& [key, entry] : data.items()) {
        if (!data.is_structured()) return;
        auto deeper = path;
        deeper.push_back(data.is_array() ? std::format("[{}]", place++) : key);
        find_names(entry, below || (data.is_object() && fields.contains(key)), deeper, name, found);
    }
}

}  // namespace

Outcome<std::string> with_new_name(std::string text, const std::string& old_name,
                                   const std::string& new_name) {
    const auto content = yaml::read(text, "This file");
    if (!content) return content.problem();
    std::vector<std::pair<yaml::Path, std::string>> places;
    find_names(content.value(), false, {}, old_name, places);
    for (const auto& [path, value] : places) {
        auto changed = yaml::set(text, path, Json(new_name + value.substr(old_name.size())));
        if (!changed) return changed.problem();
        text = std::move(changed.value());
    }
    return text;
}

}  // namespace matrix::project
