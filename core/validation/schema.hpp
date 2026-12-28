#pragma once

#include <limits>
#include <string>
#include <string_view>
#include <vector>

#include "core/commands/command.hpp"
#include "core/units/quantity.hpp"

namespace matrix::validation {

inline constexpr std::string_view kNeoHookean = "neo-Hookean";
inline constexpr std::string_view kActive = "active fiber stress";
inline constexpr double kEndless = std::numeric_limits<double>::infinity();

/// Another field and its values, such as {"kind", {"move"}}. Its name is from the same block, or with a dot
/// from the top of the file.
struct When {
    std::string field;
    std::vector<std::string> values;
};

/// One field of a settings file. The checks, the forms, and the reference are all made from it.
struct Field {
    std::string name = {};  ///< "*" stands for any name, chosen by the user
    std::string kind = {};  ///< as InputInfo::kind, or block (of fields), or list (of blocks)
    std::string help = {};
    std::vector<Field> fields = {};  ///< of a block, or of each block of a list
    bool required = true;
    std::string standard = {};              ///< text for the file, used when the field is left out
    std::vector<std::string> choices = {};  ///< text for the file
    double low = -kEndless;                 ///< in SI units
    double high = kEndless;
    bool with_limits = false;              ///< the limits themselves are possible too
    std::size_t count = 1;                 ///< above 1: a list of this many values. 0: of any number
    When when = {};                        ///< the field exists only then
    When needed_when = {};                 ///< the field is required only then
    std::vector<std::string> unless = {};  ///< not needed, and not allowed, beside one of these
};

/// What an outside tool can do for a study.
enum class ToolJob { kMesher, kSolver };
/// The core knows no tool by name, so each is added when the program starts. The first one is the standard.
void offer_tool(ToolJob job, const std::string& name);
std::vector<std::string> offered_tools(ToolJob job);

/// All fields of a study file, as one block. An answer stays as it is, also when a tool is added later.
const Field& study_fields();

/// The same for a study with a list of parts.

const Field& setup_fields();
/// Names and units of the values that a material can have there.
std::vector<std::pair<std::string, units::Dimension>> setup_material_fields();

/// All fields of a kind of file, for forms and the reference: study, or setup for one with a list of parts.
Outcome<Json> make_schema(const std::string& kind);

/// Finds "length" or "force". Nothing when the kind is not a quantity.
const units::Dimension* find_dimension(std::string_view kind);

}  // namespace matrix::validation
