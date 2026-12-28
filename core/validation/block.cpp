#include "core/validation/block.hpp"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <format>

#include "core/files/yaml_node.hpp"

namespace matrix::validation {
namespace {

using Type = YAML::NodeType;

constexpr const char* kLikeExamples = "Write it as in examples/";

std::string kind_of(Type::value type) {
    if (type == Type::Sequence) return "a list";
    return type == Type::Map ? "a block of fields" : "one value";
}

std::string joined(const std::vector<std::string>& words, std::string_view between) {
    std::string all;
    for (const auto& word : words) all += (all.empty() ? "" : std::string(between)) + word;
    return all;
}

std::string shortened(const std::string& text) {
    return text.size() < 40 ? text : text.substr(0, 40) + "...";
}

/// [a, b] for a list, and a for one word, also when it stands alone in a list.
std::string as_choice(const std::vector<std::string>& words) {
    return words.size() == 1 ? words[0] : "[" + joined(words, ", ") + "]";
}

/// How many letters are wrong, missing, too many, or changed places with their neighbour.
std::size_t distance(const std::string& a, const std::string& b) {
    std::vector<std::vector<std::size_t>> d(a.size() + 1, std::vector<std::size_t>(b.size() + 1));
    for (std::size_t i = 0; i <= a.size(); ++i) d[i][0] = i;
    for (std::size_t j = 0; j <= b.size(); ++j) d[0][j] = j;
    for (std::size_t i = 1; i <= a.size(); ++i) {
        for (std::size_t j = 1; j <= b.size(); ++j) {
            const std::size_t change = a[i - 1] == b[j - 1] ? 0 : 1;
            d[i][j] = std::min({d[i - 1][j] + 1, d[i][j - 1] + 1, d[i - 1][j - 1] + change});
            if (i > 1 && j > 1 && a[i - 1] == b[j - 2] && a[i - 2] == b[j - 1]) {
                d[i][j] = std::min(d[i][j], d[i - 2][j - 2] + 1);
            }
        }
    }
    return d[a.size()][b.size()];
}

/// The known name that the user most likely meant, or nothing.
std::string nearest(const std::string& name, const std::vector<std::string>& known) {
    if (name.size() > 60) return "";
    std::string best;
    std::size_t fewest = 1 + name.size() / 4;
    for (const auto& one : known) {
        if (const auto wrong = distance(name, one); wrong <= fewest && (best.empty() || wrong < fewest)) {
            fewest = wrong;
            best = one;
        }
    }
    return best;
}

}  // namespace

Block::Block(Findings& found, YAML::Node node, const Field& about, std::string path)
    : found_(&found), about_(&about), path_(std::move(path)), line_(node.Mark().line + 1) {
    for (const auto& pair : node) {
        const int name_line = pair.first.Mark().line + 1;
        if (!pair.first.IsScalar()) {
            add(name_line, "", "The name of a field is not plain text", kLikeExamples);
            continue;
        }
        const auto& name = pair.first.Scalar();
        // An empty value has the line where the reader noticed it, which may be the next one.
        const int line = pair.second.IsNull() ? name_line : pair.second.Mark().line + 1;
        const auto old = std::ranges::find(entries_, name, &Entry::name);
        if (old != entries_.end()) {
            add(name_line, name, "This field is there twice", "Remove one of them");
            *old = {name, name_line, line, pair.second};
        } else {
            entries_.push_back({name, name_line, line, pair.second});
        }
    }
}

std::string Block::path_of(const std::string& name) const {
    if (name.empty() || path_.empty()) return path_ + name;
    return path_ + "." + name;
}

void Block::add(int line, const std::string& name, std::string text, std::string fix, std::string code,
                bool stops) {
    found_->problems.push_back(
        {{std::move(code), std::move(text), std::move(fix)}, line, path_of(name), stops});
}

void Block::note(const std::string& name, std::string text, std::string fix, std::string code, bool stops) {
    const auto* entry = find(name);
    add(entry != nullptr ? entry->line : line_, name, std::move(text), std::move(fix), std::move(code),
        stops);
}

void Block::note_at_name(const std::string& name, std::string text, std::string fix, bool stops) {
    const auto* entry = find(name);
    add(entry != nullptr ? entry->name_line : line_, name, std::move(text), std::move(fix), "E-CONFIG",
        stops);
}

const Block::Entry* Block::find(const std::string& name) const {
    const auto found = std::ranges::find(entries_, name, &Entry::name);
    return found == entries_.end() ? nullptr : &*found;
}

bool Block::has(const std::string& name) const { return find(name) != nullptr; }

std::vector<std::string> Block::names() const {
    std::vector<std::string> list;
    for (const auto& entry : entries_) list.push_back(entry.name);
    return list;
}

std::string Block::raw(const std::string& name) const {
    const auto* entry = find(name);
    return entry != nullptr && entry->value.IsScalar() ? entry->value.Scalar() : "";
}

std::string Block::standard(const std::string& name) const {
    const auto* field = about(name);
    return field != nullptr ? field->standard : "";
}

bool Block::holds(const When& when) const {
    const bool from_top = when.field.find('.') != std::string::npos;
    const auto value = found_->chosen.find(from_top ? when.field : path_of(when.field));
    return value != found_->chosen.end() &&
           std::ranges::find(when.values, value->second) != when.values.end();
}

const Field* Block::about(const std::string& name) const {
    for (const auto& field : about_->fields) {
        if ((field.name == name || field.name == "*") && (field.when.field.empty() || holds(field.when))) {
            return &field;
        }
    }
    return nullptr;
}

std::optional<YAML::Node> Block::get(const Field& field, Type::value type) {
    const auto* entry = find(field.name);
    const bool replaced = std::ranges::any_of(field.unless, [&](const auto& other) { return has(other); });
    if (entry == nullptr) {
        if (replaced) return std::nullopt;
        const bool needed = !field.needed_when.field.empty() && holds(field.needed_when);
        if (field.required || needed) {
            add(line_, field.name, "This field is missing", "Add it");
        } else if (field.kind != "item") {
            found_->defaults.push_back(path_of(field.name));
        }
        return std::nullopt;
    }
    const auto& node = entry->value;
    if (node.IsNull() || (type == Type::Scalar && node.IsScalar() && node.Scalar().empty())) {
        add(entry->line, field.name, "This field is empty", "Give a value, or remove it");
    } else if (node.Type() != type) {
        add(entry->line, field.name, std::format("This is {}, not {}", kind_of(node.Type()), kind_of(type)),
            kLikeExamples);
    } else {
        return node;
    }
    return std::nullopt;
}

std::string Block::text(const std::string& name) {
    const auto* field = about(name);
    if (field == nullptr) return "";
    const auto node = get(*field, Type::Scalar);
    if (!node) return field->standard;
    const auto& value = node->Scalar();
    if (!field->choices.empty() && std::ranges::find(field->choices, value) == field->choices.end()) {
        note(name, std::format("\"{}\" is not known here", shortened(value)),
             std::format("Use {}", joined(field->choices, " or ")));
        return field->standard;
    }
    found_->chosen[path_of(name)] = value;
    return value;
}

std::optional<double> Block::number(const Field& field, const YAML::Node& node, int line) {
    if (!node.IsScalar()) {
        add(line, field.name, std::format("This is {}, not one value", kind_of(node.Type())), kLikeExamples);
        return std::nullopt;
    }
    const auto value = units::parse_quantity(node.Scalar(), *find_dimension(field.kind));
    if (!value) {
        const auto& problem = value.problem();
        add(line, field.name, problem.text, problem.fix, problem.code);
        return std::nullopt;
    }
    const double si = value.value().si;
    const bool inside =
        field.with_limits ? field.low <= si && si <= field.high : field.low < si && si < field.high;
    if (!inside || !std::isfinite(si)) {
        const auto limits = std::isfinite(field.high)
                                ? std::format("from {:g} to {:g}", field.low, field.high)
                                : std::format("above {:g}", field.low);
        add(line, field.name, std::format("{} is not possible here", shortened(node.Scalar())),
            std::format("Give a value {}, in SI units", limits));
        return std::nullopt;
    }
    return si;
}

double Block::quantity(const std::string& name) {
    const auto* field = about(name);
    if (field == nullptr) return 0.0;
    if (const auto node = get(*field, Type::Scalar)) {
        if (const auto value = number(*field, *node, find(name)->line)) return *value;
    }
    if (field->standard.empty()) return 0.0;
    return units::parse_quantity(field->standard, *find_dimension(field->kind)).value().si;
}

int Block::whole(const std::string& name) {
    const auto& field = *about(name);
    int value = 0;
    std::from_chars(field.standard.data(), field.standard.data() + field.standard.size(), value);
    const auto node = get(field, Type::Scalar);
    if (!node) return value;
    const auto& text = node->Scalar();
    int read = 0;
    const auto [stop, error] = std::from_chars(text.data(), text.data() + text.size(), read);
    if (error != std::errc{} || stop != text.data() + text.size() || read < field.low || read > field.high) {
        note(name,
             std::format("\"{}\" is not a whole number from {} to {}", shortened(text),
                         static_cast<long>(field.low), static_cast<long>(field.high)),
             "Write a number such as 4");
        return value;
    }
    return read;
}

std::vector<std::string> Block::words(const std::string& name) {
    const auto& field = *about(name);
    const auto* entry = find(name);
    const bool is_list = entry != nullptr && entry->value.IsSequence();
    const auto node = get(field, is_list ? Type::Sequence : Type::Scalar);
    if (!node) return {};
    std::vector<std::string> words;
    if (!is_list) words.push_back(node->Scalar());
    if (is_list) {
        for (const auto& one : *node) words.push_back(one.IsScalar() ? one.Scalar() : "");
    }
    for (const auto& choice : field.choices) {
        const auto wanted = as_choice(words);
        if (choice != wanted && choice != "[" + wanted + "]") continue;
        found_->chosen[path_of(name)] = choice;
        return words;
    }
    note(name, "This is not known here", std::format("Use {}", joined(field.choices, " or ")));
    return {};
}

bool Block::flag(const std::string& name) {
    const auto& field = *about(name);
    const auto node = get(field, Type::Scalar);
    if (!node) return field.standard == "true";
    if (node->Scalar() != "true" && node->Scalar() != "false") {
        note(name, std::format("\"{}\" is not known here", shortened(node->Scalar())), "Use true or false");
    }
    return node->Scalar() == "true";
}

Json Block::table(const std::string& name) {
    const auto node = get(*about(name), Type::Map);
    if (!node) return nullptr;
    auto fields = yaml::data_of(*node, name);
    if (!fields) {
        note(name, fields.problem().text, fields.problem().fix);
        return nullptr;
    }
    return std::move(fields.value());
}

Json Block::tool_sections() {
    Json all = Json::object();
    std::vector<std::string> known;
    for (const auto& field : about_->fields) known.push_back(field.name);
    for (const auto& entry : entries_) {
        const auto* field = about(entry.name);
        if (field == nullptr || field->name != "*") continue;
        const auto near = nearest(entry.name, known);
        if (!near.empty() || !(entry.value.IsMap() || entry.value.IsSequence())) {
            note_at_name(entry.name, "This name is not known here",
                         near.empty() ? "Only the section of a tool has a name of its own"
                                      : std::format("Did you mean \"{}\"?", near));
        } else if (auto read = yaml::data_of(entry.value, entry.name)) {
            all[entry.name] = std::move(read.value());
        } else {
            note(entry.name, read.problem().text, read.problem().fix);
        }
    }
    return all;
}

bool Block::is_quantity(const std::string& name) const {
    const auto* field = about(name);
    return field != nullptr && field->name == name && find_dimension(field->kind) != nullptr;
}

std::vector<std::string> Block::free_words(const std::string& name) {
    const auto* entry = find(name);
    const bool alone = entry != nullptr && entry->value.IsScalar();
    const auto node = get(*about(name), alone ? Type::Scalar : Type::Sequence);
    if (!node) return {};
    if (alone) return {node->Scalar()};
    std::vector<std::string> words;
    for (const auto& one : *node) {
        if (one.IsScalar()) {
            words.push_back(one.Scalar());
        } else {
            note(name, "This list holds more than words", kLikeExamples);
        }
    }
    return words;
}

std::vector<double> Block::free_row(const std::string& name) {
    const auto& field = *about(name);
    const auto node = get(field, Type::Sequence);
    std::vector<double> values;
    if (!node) return values;
    for (const auto& one : *node) values.push_back(number(field, one, one.Mark().line + 1).value_or(0.0));
    return values;
}

std::vector<std::array<double, 2>> Block::pairs(const std::string& name) {
    const auto node = get(*about(name), Type::Sequence);
    std::vector<std::array<double, 2>> all;
    if (!node) return all;
    const Field time{.name = name, .kind = "time"}, value{.name = name, .kind = "number"};
    for (const auto& one : *node) {
        const int line = one.Mark().line + 1;
        if (!one.IsSequence() || one.size() != 2) {
            add(line, name, "This is not a pair of a time and a number", "Write it as [0.5 s, 1]");
            continue;
        }
        all.push_back({number(time, one[0], line).value_or(0.0), number(value, one[1], line).value_or(0.0)});
    }
    return all;
}

std::optional<std::vector<double>> Block::row(const std::string& name) {
    const auto* field = about(name);
    if (field == nullptr) return std::nullopt;
    const auto node = get(*field, Type::Sequence);
    if (!node) return std::nullopt;
    if (field->count > 0 && node->size() != field->count) {
        note(name, std::format("This has {} values, not {}", node->size(), field->count), kLikeExamples);
        return std::nullopt;
    }
    std::vector<double> values;
    for (const auto& one : *node) {
        values.push_back(number(*field, one, one.Mark().line + 1).value_or(0.0));
    }
    return values;
}

std::optional<Block> Block::block(const std::string& name) {
    const auto* field = about(name);
    if (field == nullptr) return std::nullopt;
    auto named = *field;
    named.name = name;  // for "*"
    const auto node = get(named, Type::Map);
    if (!node) return std::nullopt;
    return Block(*found_, *node, *field, path_of(name));
}

std::vector<Block> Block::list(const std::string& name) {
    const auto& field = *about(name);
    std::vector<Block> blocks;
    const auto node = get(field, Type::Sequence);
    if (!node) return blocks;
    for (std::size_t i = 0; i < node->size(); ++i) {
        const auto one = (*node)[i];
        const auto place = std::format("{}[{}]", name, i + 1);
        if (one.IsMap()) {
            blocks.emplace_back(*found_, one, field, path_of(place));
        } else {
            add(one.Mark().line + 1, place,
                std::format("This is {}, not a block of fields", kind_of(one.Type())), kLikeExamples);
        }
    }
    return blocks;
}

void Block::finish() {
    std::vector<std::string> known;
    for (const auto& field : about_->fields) {
        if (about(field.name) == &field) known.push_back(field.name);
    }
    for (const auto& entry : entries_) {
        const auto* field = about(entry.name);
        if (field == nullptr) {
            const auto near = nearest(entry.name, known);
            add(entry.name_line, entry.name, "This name is not known here",
                near.empty() ? std::format("Known here: {}", joined(known, ", "))
                             : std::format("Did you mean \"{}\"?", near));
            continue;
        }
        for (const auto& other : field->unless) {
            if (!has(other)) continue;
            add(entry.name_line, entry.name, std::format("This does not go together with \"{}\"", other),
                "Remove one of them");
        }
    }
}

}  // namespace matrix::validation
