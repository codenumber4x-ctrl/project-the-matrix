#pragma once

#include <yaml-cpp/yaml.h>

#include <map>
#include <optional>

#include "core/validation/schema.hpp"
#include "core/validation/study.hpp"

namespace matrix::validation {

/// What was found so far. `chosen` holds the values that other fields depend on, by their full name.
struct Findings {
    std::vector<Mistake> problems;
    std::vector<std::string> defaults;
    std::map<std::string, std::string> chosen;
};

/// One block of a settings file, read as its schema says. Every fault is noted with its line and field, and
/// reading goes on, so that all are found at once.
class Block {
  public:
    Block(Findings& found, YAML::Node node, const Field& about, std::string path);

    /// Empty when the field is missing or wrong. A missing one is noted if it is needed.
    [[nodiscard]] std::string text(const std::string& name);
    [[nodiscard]] double quantity(const std::string& name);
    [[nodiscard]] int whole(const std::string& name);
    /// One word or a list of words, together one of the choices.
    [[nodiscard]] std::vector<std::string> words(const std::string& name);
    [[nodiscard]] bool flag(const std::string& name);
    /// Fields that somebody else checks, as they are. Null when they are left out.
    [[nodiscard]] Json table(const std::string& name);
    [[nodiscard]] std::optional<std::vector<double>> row(const std::string& name);
    [[nodiscard]] std::optional<Block> block(const std::string& name);
    [[nodiscard]] std::vector<Block> list(const std::string& name);
    /// Notes names that are not in the schema, and fields that do not go together.
    void finish();

    [[nodiscard]] bool has(const std::string& name) const;
    [[nodiscard]] std::vector<std::string> names() const;
    [[nodiscard]] std::string raw(const std::string& name) const;       ///< as written, or empty
    [[nodiscard]] std::string standard(const std::string& name) const;  ///< what a left out field means
    void note(const std::string& name, std::string text, std::string fix, std::string code = "E-CONFIG",
              bool stops = true);
    /// The same, but at the line where the name of the field stands, not its value.
    void note_at_name(const std::string& name, std::string text, std::string fix, bool stops = true);

  private:
    struct Entry {
        std::string name;
        int name_line;
        int line;
        YAML::Node value;
    };
    [[nodiscard]] const Entry* find(const std::string& name) const;
    [[nodiscard]] const Field* about(const std::string& name) const;
    [[nodiscard]] bool holds(const When& when) const;
    [[nodiscard]] std::optional<YAML::Node> get(const Field& field, YAML::NodeType::value type);
    [[nodiscard]] std::optional<double> number(const Field& field, const YAML::Node& node, int line);
    [[nodiscard]] std::string path_of(const std::string& name) const;
    void add(int line, const std::string& name, std::string text, std::string fix,
             std::string code = "E-CONFIG", bool stops = true);

    Findings* found_;
    const Field* about_;
    std::string path_;
    int line_;
    std::vector<Entry> entries_;
};

/// The fields of a settings file. Nothing, and one more problem, when it is no YAML or holds no fields.
std::optional<YAML::Node> only_document(const std::string& text, std::vector<Mistake>& problems);

/// The text of a settings file. E-READ when it is no text in UTF-8.
Outcome<std::string> read_settings_file(const std::filesystem::path& file);
/// Its format, name, and description.
void read_head(Block& top, std::string& name, std::string& description);

/// The part that a study names, with its file.
struct ChosenPart {
    std::string name;
    std::filesystem::path shape;
    std::string units;
    std::string credit;
};
ChosenPart read_part(Block& top, const std::filesystem::path& folder, const Surroundings& project);

struct Limits {
    int cores = 1;
    double time_s = 3600.0;
};
Limits read_limits(Block& top);

/// Checks that need more than one field, such as two holds that touch. The faults are noted in `step`.
void validate_study(const Study& study, Block& step, bool has_activation);

}  // namespace matrix::validation
