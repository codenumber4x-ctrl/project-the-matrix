#pragma once

#include "adapters/commands/inputs.hpp"

/// Files of parts and meshes inside a project folder. A file is never replaced by another one, so undo makes
/// everything fit again.
namespace matrix::commands {

/// The file of an item, as it was read into the project.
Outcome<geometry::Imported> read_item(const std::filesystem::path& folder, const Item& item);

struct KeptFile {
    std::string file;         ///< from the project folder
    std::string fingerprint;  ///< SHA-256
};
/// Writes data to geometry/. The same content is stored once, and another content gets another name.
Outcome<KeptFile> keep(const std::filesystem::path& folder, const std::string& name, std::string_view data);
/// A copy of a file from outside.
Outcome<KeptFile> keep_copy(const std::filesystem::path& folder, const std::filesystem::path& source);

/// Fills in what is known about a shape: size, volume, faults, and the state of the item.
void describe(Item& part, const geometry::FileCheck& check);
void describe_mesh(Item& mesh, const Json& facts, const std::vector<Problem>& warnings);

/// The items that were named, or all parts that are not suppressed.
Outcome<std::vector<Item>> chosen_parts(const Session& session, const Json& inputs, const std::string& name);

/// Meshes of a part that no longer fit its shape. Nothing is deleted.
Outcome<Result> mark_meshes(Session& session, const std::string& part, const std::string& why);

/// "low-tendon" for "Low tendon".
std::string file_name(const std::string& name);

/// Several jobs side by side. Each call gets the number of its job. Ends early when `stop` is true.
void side_by_side(std::size_t jobs, int workers, const std::atomic<bool>& stop,
                  const std::function<void(std::size_t)>& work);

}  // namespace matrix::commands
