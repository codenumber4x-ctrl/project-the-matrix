#pragma once

#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "adapters/contract/tools.hpp"

namespace matrix::adapters {

using KnownCatalogue = std::shared_ptr<const Catalogue>;

/// What the tool can do, as the tool itself says. The answer is kept in the cache, and asked for again when
/// the program changes.
Outcome<KnownCatalogue> catalogue_of(const Adapter& tool);

/// By name, by the tool's second name, or as KIND/NAME, because some tools use a name for several kinds.
Outcome<Json> find_feature(const Catalogue& catalogue, const std::string& name);
/// A setting written as FEATURE.SETTING, or as KIND/FEATURE.SETTING.
struct FoundSetting {
    Json feature;
    Json setting;
    std::string name;  ///< KIND/FEATURE.SETTING, the only name that is never in doubt
};
Outcome<FoundSetting> find_setting(const Catalogue& catalogue, const std::string& name);

struct Search {
    std::string words;  ///< all of them must appear in a name, a kind, or a help text
    std::string kind;
    std::string label;
    std::size_t from = 0;
    std::size_t count = 50;
};
/// {total, from, features}, where each feature has only its name, kind, group, label, help, and settings
/// count.
Json list_features(const std::vector<KnownCatalogue>& catalogues, const Search& search);

/// Whether the feature has settings with these names, and whether each value is one of its choices.
std::optional<Problem> check_values(const Json& feature, const Json& values);

/// Text that a person typed, as the value that this setting needs: "1e-6" for a number, "0, 0, 1" for a list.
Outcome<Json> read_value(const Json& setting, const std::string& words);

/// The same for all values of a feature that are text. Where one number is asked for, there may be several.
Outcome<Json> read_values(const Json& feature, Json values);

/// Available, Tested, or Validated. The last two only with the ID of a test, from labels.yaml.
struct Label {
    std::string name = "Available";
    std::string proof;
};
Label label_of(const std::string& tool, const Json& feature);

/// Names that only the kept catalogue has, or only the tool. Asks the tool again.
Outcome<std::vector<std::string>> compare_with_tool(const Adapter& tool);

}  // namespace matrix::adapters
