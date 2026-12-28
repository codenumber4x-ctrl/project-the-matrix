#pragma once

#include <optional>

#include "core/commands/session.hpp"
#include "core/results/reader.hpp"

/// What the commands on results share.
namespace matrix::inputs {

/// Empty if it was left out
std::string text(const Json& inputs, const char* name);
/// A run of the open project, by ID or name, or else a folder or a file
Outcome<std::filesystem::path> place_of(const Session& session, const std::string& run);
Outcome<results::Run> run_in(const Session& session, const Json& inputs, const char* name = "run");
/// The inputs field and part, as one number for each place
Outcome<results::Field> numbers_of(const results::Run& run, const Json& inputs);
/// Three lengths, each with its unit
Outcome<results::Point> point_in(const Json& inputs, const char* name);
/// E-DECLINED if the file exists and the user did not say yes
std::optional<Problem> would_replace(const Json& inputs, const std::string& target);

inline InputInfo needed(std::string name, std::string kind, std::string help) {
    return {std::move(name), std::move(kind), std::move(help), true, nullptr, {}};
}
inline InputInfo maybe(std::string name, std::string kind, std::string help, Json standard = nullptr,
                       std::vector<std::string> choices = {}) {
    return {std::move(name), std::move(kind),     std::move(help),
            false,           std::move(standard), std::move(choices)};
}

inline const InputInfo kRun =
    needed("run", "item", "A run of the project, a study for its last run, or the folder of a run");
inline const InputInfo kField = needed("field", "text", "Such as stress, with or without its unit");
inline const InputInfo kPart =
    maybe("part", "text", "x, y, z, or size of a movement or force. xx, yy, zz, xy, yz, or xz of a stress");
inline const InputInfo kYes = maybe("yes", "flag", "Replace a file that exists", false);

}  // namespace matrix::inputs
