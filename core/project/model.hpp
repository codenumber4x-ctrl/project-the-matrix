#pragma once

#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "core/files/yaml.hpp"
#include "core/project/project.hpp"

namespace matrix::project {

inline constexpr int kFormat = 1;
inline const std::string kProjectFile = "project.yaml";

/// The text files of a project by their name, such as project.yaml and studies/lift.yaml.
using Texts = std::map<std::string, std::string>;

/// One entry of the list of items. Its text stays as it is until the item changes.
struct Entry {
    Item item{};
    Json unknown = Json::object();  ///< fields of a newer version or an unknown tool, kept unchanged
    std::string sha256{};           ///< of its file, if this is an imported original
    std::string text{};             ///< whole lines, starting with a dash
};

/// All of a project that is kept as text. A copy is cheap, because entries and texts are shared.
class Model {
  public:
    /// E-FORMAT with the line if it cannot be read. Newer formats can be read too.
    static Outcome<Model> read(const Texts& files);

    /// All files, exactly as they are to be saved.
    [[nodiscard]] Texts files() const;
    [[nodiscard]] std::string project_text() const;
    /// Null if there is no such file. Not for project.yaml.
    [[nodiscard]] const std::string* text(const std::string& file) const;
    void set_text(const std::string& file, const std::string& text);
    void remove_text(const std::string& file) { texts_.erase(file); }

    /// All fields of project.yaml but the items.
    [[nodiscard]] const Json& settings() const { return settings_; }
    /// Changes one of them. Without a value, it is removed.
    Outcome<Model> with_setting(const yaml::Path& path, const std::optional<Json>& value) const;

    [[nodiscard]] const std::vector<std::shared_ptr<const Entry>>& entries() const { return entries_; }
    /// Null if there is none.
    [[nodiscard]] const Entry* find(const std::string& id) const;
    [[nodiscard]] const Entry* with_file(const std::string& file) const;
    void put(Item item, const std::string& sha256);
    void remove(const std::string& id);

    /// The highest number that an ID of this kind ever had.
    [[nodiscard]] long counted(const std::string& kind) const;
    /// Writes down the numbers in use, so that no ID is used twice.
    void count_ids();

  private:
    std::string head_{};        // project.yaml before the items
    std::string items_line_{};  // the line "items:", and comments up to the first item
    std::string tail_{};        // what follows after the items
    std::string indent_ = "  ";
    std::shared_ptr<const std::string> as_read_;  // the whole text, until something in it changes
    Json settings_ = Json::object();
    std::vector<std::shared_ptr<const Entry>> entries_{};
    std::map<std::string, std::shared_ptr<const std::string>> texts_{};
};

/// Made by a run, a camera, or a room, so nothing is made from it.
inline bool is_result(const std::string& kind) {
    return kind == "run" || kind == "picture" || kind == "sound";
}

/// Marks meshes and runs that no longer fit, because something they were made from differs between the two.
/// Items in `spared` are left alone.
void mark_out_of_date(const Model& before, Model& after, const std::set<std::string>& spared);

/// Items in which this parameter is used, directly or through another one.
std::vector<std::string> where_used(const Model& model, const std::string& parameter);

/// Items that speak of this one, by its ID or its name.
std::vector<std::string> mentioned_by(const Model& model, const Item& item);
/// Items and parameters that this one needs, directly or through another one.
struct Needs {
    std::vector<std::string> items{};
    std::set<std::string> parameters{};
};
Needs needs_of(const Model& model, const Item& item);

/// Calls `visit` with each piece of text in the data, but not with the names of fields.
template <class Visit>
void for_each_text(const Json& data, const Visit& visit) {
    if (data.is_string()) visit(data.get_ref<const std::string&>());
    if (!data.is_structured()) return;
    for (const auto& entry : data) for_each_text(entry, visit);
}

/// A study and other files speak of items by name. Puts the new name in the place of the old one there.
Outcome<std::string> with_new_name(std::string text, const std::string& old_name,
                                   const std::string& new_name);

/// A file name that people can read, such as compact_bone for "compact bone".
std::string file_name_for(const std::string& name);

}  // namespace matrix::project
