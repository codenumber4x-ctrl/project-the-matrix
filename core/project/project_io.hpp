#pragma once

#include <filesystem>
#include <map>
#include <string>
#include <vector>

#include "core/files/atomic_write.hpp"
#include "core/project/model.hpp"

namespace matrix::project {

/// project.yaml, and all YAML files in studies/, materials/, devices/, and regions/. `more` are other files
/// to read. Files that are gone are left out.
Outcome<Texts> read_texts(const std::filesystem::path& folder, const std::set<std::string>& more = {});

/// Time and size of the same files, to see quickly whether another program changed one.
using Stamps = std::map<std::string, std::pair<std::filesystem::file_time_type, std::uintmax_t>>;
Stamps stamps_of(const std::filesystem::path& folder, const Texts& known);

/// Writes and removes files, so that `before` becomes `after`. If one fails, the ones before it are put back.
Outcome<files::Written> write_texts(const std::filesystem::path& folder, const Texts& before,
                                    const Texts& after);

Outcome<files::Written> make_folder(const std::filesystem::path& folder);
/// The first files of a new project.
Outcome<Texts> first_texts(const std::string& name);
/// Copies what belongs to a project, but no results, no cache, and no history.
Outcome<files::Written> copy_project(const std::filesystem::path& from, const std::filesystem::path& to);

/// Brings an older format up to date, in a new folder beside the old one. Gives the folder to open.
Outcome<std::filesystem::path> upgrade(const std::filesystem::path& folder);
/// The history keeps texts as JSON, which allows only UTF-8.
bool is_utf8(const std::string& text);

/// Of a project file that can be read. Zero if none is written there.
long format_of(const std::string& project_text);

/// What the list of items cannot know by itself: files that are gone, and studies that cannot be read. By ID.
struct State {
    std::string state{};
    std::string note{};
};
std::map<std::string, State> find_states(const std::filesystem::path& folder, const Model& model);

/// Where the file of an item is. A link leads out of the project.
std::filesystem::path place_of(const std::filesystem::path& folder, const std::string& file);

/// The newest first.
std::vector<std::filesystem::path> recent_projects();
void remember_project(const std::filesystem::path& folder);

struct Autosave {
    std::string time{};  ///< UTC, such as 20261227T124120Z
    std::filesystem::path folder;
};
/// Copies of all text files, the newest first.
std::vector<Autosave> list_autosaves(const std::filesystem::path& folder);
/// Makes one if the last is older than the user's setting asks for, and removes old ones.
void autosave(const std::filesystem::path& folder, const Texts& texts);

}  // namespace matrix::project
