// Files that moved, and items from another project
#include <algorithm>
#include <format>

#include "core/commands/handlers.hpp"
#include "core/commands/session_state.hpp"
#include "core/files/contains.hpp"
#include "core/files/fingerprint.hpp"
#include "core/security/trust.hpp"

namespace matrix {
namespace {

namespace fs = std::filesystem;
using project::Entry;
using project::Model;

Outcome<Result> find_missing_files(Session& session, const Json& inputs, Progress& progress) {
    auto& state = Inside::of(session);
    const auto project = state.project();
    if (project->read_only) return *project->read_only;
    std::vector<const Entry*> missing;
    const auto model = state.model();
    for (const auto& item : session.items()) {
        if (item.state == "missing") missing.push_back(model->find(item.id));
    }
    // Same fingerprint means same file. A file that only has the same name is another one.
    std::map<std::string, fs::path> found;
    const fs::path folder = inputs.value("folder", "");
    if (!folder.empty() && !fs::is_directory(folder)) {
        return Problem{"E-NOTFOUND", std::format("There is no folder {}", folder.string()), "Check the name"};
    }
    if (!folder.empty() && !missing.empty()) {
        std::error_code failed;
        const auto options = fs::directory_options::skip_permission_denied;
        for (const auto& file : fs::recursive_directory_iterator(folder, options, failed)) {
            if (progress.stop || found.size() == missing.size()) break;
            const bool possible = std::ranges::any_of(missing, [&](const Entry* entry) {
                return fs::path(entry->item.file).extension() == file.path().extension();
            });
            if (!possible || !file.is_regular_file(failed)) continue;
            if (progress.tell) progress.tell(-1, file.path().filename().string());
            const auto fingerprint = files::fingerprint(file.path());
            if (!fingerprint) continue;
            for (const Entry* entry : missing) {
                if (entry->sha256 == fingerprint.value()) found.emplace(entry->item.id, file.path());
            }
        }
    }
    Json list = Json::array();
    for (const Entry* entry : missing) {
        const auto place = found.find(entry->item.id);
        if (place != found.end()) {
            const auto target = project::place_of(project->folder, entry->item.file);
            fs::create_directories(target.parent_path());
            fs::copy_file(place->second, target, fs::copy_options::overwrite_existing);
        }
        list.push_back({{"item", entry->item.id},
                        {"file", entry->item.file},
                        {"found", place != found.end() ? Json(place->second.string()) : Json()}});
    }
    if (!found.empty()) {
        auto states = project::find_states(project->folder, *model);
        std::vector<std::string> ids;
        for (const auto& [id, path] : found) ids.push_back(id);
        {
            const std::unique_lock lock(state.guard);
            project->states = std::move(states);
        }
        state.tell({"FindMissingFiles", ids});
    }
    std::vector<Problem> notes;
    if (found.size() < missing.size() && !folder.empty()) {
        notes.push_back({"E-NOTFOUND", std::format("{} files were not found", missing.size() - found.size()),
                         "Search another folder. Only a file with the same content counts"});
    }
    return Result{.value = {{"missing", list}}, .warnings = notes};
}

/// Copies items from one project into the open one, and keeps track of their new IDs and names.
class Taking {
  public:
    Taking(Session& session, const fs::path& other, const Model& from, bool link, bool replace)
        : session_(session), other_(other), from_(from), link_(link), replace_(replace) {}

    std::optional<Problem> take(const std::vector<const Entry*>& entries) {
        for (const auto* entry : entries) {
            if (const auto problem = plan(*entry)) return problem;
        }
        for (const auto* entry : entries) {
            if (const auto problem = entry->item.file.empty() ? std::nullopt : bring_file(*entry))
                return problem;
            Item item = entry->item;
            item.id = ids_.at(entry->item.id);
            item.name = names_.at(entry->item.id);
            item.file = files_[entry->item.id];
            item.parent = ids_.contains(item.parent) ? ids_.at(item.parent) : "";
            rename_ids(item.settings);
            if (link_) {
                item.settings["link"] = {{"project", fs::relative(other_, session_.folder()).string()},
                                         {"item", entry->item.id}};
            }
            if (const auto done = session_.put(item); !done) return done.problem();
        }
        return std::nullopt;
    }

    [[nodiscard]] Json ids() const { return ids_; }

  private:
    std::optional<Problem> plan(const Entry& entry) {
        const Item& item = entry.item;
        std::string name = item.name;
        const auto same = [&](const std::string& wanted) -> std::optional<Item> {
            for (const auto& own : session_.items()) {
                if (own.kind == item.kind && own.name == wanted) return own;
            }
            return std::nullopt;
        };
        const auto present = same(name);
        for (int number = 2; !replace_ && same(name); ++number)
            name = std::format("{}-{}", item.name, number);
        ids_[item.id] = present && replace_ ? present->id : session_.new_id(item.kind);
        names_[item.id] = name;
        if (present && replace_) files_[item.id] = present->file;
        return std::nullopt;
    }

    void rename_ids(Json& data) const {
        if (data.is_string() && ids_.contains(data.get<std::string>()))
            data = ids_.at(data.get<std::string>());
        if (!data.is_structured()) return;
        for (auto& entry : data) rename_ids(entry);
    }

    std::optional<Problem> bring_file(const Entry& entry) {
        const std::string& file = entry.item.file;
        std::string& target = files_[entry.item.id];
        if (link_) {
            target = fs::relative(project::place_of(other_, file), session_.folder()).string();
            return std::nullopt;
        }
        if (const std::string* text = from_.text(file)) return bring_text(entry, *text, target);
        const fs::path source = project::place_of(other_, file);
        const auto fingerprint = files::fingerprint(source);
        if (!fingerprint) return fingerprint.problem();
        const fs::path name = source.filename();
        // An original in geometry/ is never changed, so another file gets another name.
        for (int number = 1;; ++number) {
            target = "geometry/" + name.stem().string() + (number > 1 ? std::format("_{}", number) : "") +
                     name.extension().string();
            const auto place = session_.folder() / target;
            if (!fs::exists(place)) {
                fs::create_directories(place.parent_path());
                fs::copy_file(source, place);
                return std::nullopt;
            }
            const auto present = files::fingerprint(place);
            if (present && present.value() == fingerprint.value()) return std::nullopt;
        }
    }

    std::optional<Problem> bring_text(const Entry& entry, std::string text, std::string& target) {
        const std::string& name = names_.at(entry.item.id);
        const char* field = entry.item.kind == "study" ? "study" : "name";
        if (const auto renamed = name != entry.item.name ? yaml::set(text, {field}, Json(name)) : text) {
            text = renamed.value();
        } else {
            return renamed.problem();
        }
        for (const auto& [id, new_name] : names_) {
            const std::string& old_name = from_.find(id)->item.name;
            if (old_name == new_name || entry.item.kind == "material") continue;
            const auto changed = project::with_new_name(text, old_name, new_name);
            if (!changed) return changed.problem();
            text = changed.value();
        }
        if (target.empty()) {
            const auto folder = entry.item.file.substr(0, entry.item.file.find('/') + 1);
            const auto stem = folder + project::file_name_for(name);
            target = stem + ".yaml";
            for (int number = 2; session_.text(target); ++number)
                target = std::format("{}_{}.yaml", stem, number);
        } else {
            static_cast<void>(session_.text(target));
        }
        const auto done = session_.write_text(target, text);
        return done ? std::nullopt : std::optional(done.problem());
    }

    Session& session_;
    const fs::path& other_;
    const Model& from_;
    bool link_, replace_;
    std::map<std::string, std::string> ids_, names_, files_;  // by the ID in the other project
};

/// A value with the same name must mean the same here, or the item would silently change.
std::optional<Problem> take_parameters(Session& session, const Model& from,
                                       const std::set<std::string>& names) {
    for (const auto& name : names) {
        const Json fields = from.settings().at("parameters").at(name);
        const auto model = Inside::of(session).model();
        const Json* own = yaml::find(model->settings(), {"parameters", name, "value"});
        if (own != nullptr && *own == fields.at("value")) continue;
        if (own != nullptr) {
            return Problem{"E-INPUT", std::format("The parameter {} has another value in this project", name),
                           "Rename one of the two first"};
        }
        const auto changed = model->with_setting({"parameters", name}, fields);
        if (!changed) return changed.problem();
        static_cast<void>(session.text(project::kProjectFile));
        const auto done = session.write_text(project::kProjectFile, changed.value().project_text());
        if (!done) return done.problem();
    }
    return std::nullopt;
}

Outcome<Result> take_items(Session& session, const Json& inputs, Progress&) {
    fs::path other = inputs.at("project").get<std::string>();
    if (!fs::exists(other / project::kProjectFile)) {
        return Problem{"E-NOTFOUND", std::format("There is no project in {}", other.string()),
                       "Choose a folder that holds a project.yaml"};
    }
    other = fs::canonical(other);
    if (other == session.folder()) {
        return Problem{"E-INPUT", "This is the open project itself", "Use DuplicateItem to copy an item"};
    }
    const auto texts = project::read_texts(other);
    if (!texts) return texts.problem();
    if (project::format_of(texts.value().at(project::kProjectFile)) > project::kFormat) {
        return Problem{"E-VERSION", "That project was made with a newer version", "Update The Matrix"};
    }
    const auto from = Model::read(texts.value());
    if (!from) return from.problem();

    std::vector<const Entry*> entries;
    std::set<std::string> parameters;
    const auto add = [&](const Entry* entry) {
        if (!holds(entries, entry)) entries.push_back(entry);
    };
    for (const auto& wanted : inputs.at("items")) {
        const std::string name = wanted.is_string() ? wanted.get<std::string>() : wanted.dump();
        std::vector<const Entry*> found;
        for (const auto& entry : from.value().entries()) {
            if (entry->item.id == name || entry->item.name == name) found.push_back(entry.get());
        }
        if (found.size() != 1) {
            return Problem{found.empty() ? "E-NOTFOUND" : "E-INPUT",
                           std::format("{} items there are called \"{}\"", found.size(), name),
                           "Use the ID that the other project shows"};
        }
        if (project::is_result(found[0]->item.kind) || found[0]->item.kind == "mesh") {
            return Problem{"E-INPUT", std::format("A {} cannot be taken", found[0]->item.kind),
                           "Take the part or the study, and make it again"};
        }
        // Whatever it needs comes first.
        const auto needs = project::needs_of(from.value(), found[0]->item);
        for (const auto& id : needs.items) add(from.value().find(id));
        add(found[0]);
        parameters.insert(needs.parameters.begin(), needs.parameters.end());
    }
    for (const auto* entry : entries) {
        const auto ending = fs::path(entry->item.file).extension();
        if ((ending == ".py" || ending == ".so") && !is_trusted(other)) {
            return Problem{"E-CHECK",
                           std::format("{} brings code, and that project is not trusted", entry->item.name),
                           "Read the code, and trust the other project with TrustProject"};
        }
    }
    if (const auto problem = take_parameters(session, from.value(), parameters)) return *problem;
    Taking taking(session, other, from.value(), inputs.at("how") == "link",
                  inputs.at("if_exists") == "replace");
    if (const auto problem = taking.take(entries)) return *problem;
    return Result{.value = {{"items", taking.ids()}}, .warnings = {}};
}

}  // namespace

void add_taking_commands() {
    add_command(
        {.name = "FindMissingFiles",
         .group = "Project",
         .label = "Find missing files",
         .help = "Searches a folder for files that the project names but that are gone, and copies them back",
         .inputs = {{"folder", "path", "Where to search. Left out: only lists what is missing", false}},
         .is_long = true,
         .command_line = "matrix find-files FOLDER",
         .python = "project.find_files(folder)"},
        find_missing_files);
    add_command({.name = "TakeItems",
                 .group = "Project",
                 .label = "Take from another project",
                 .help = "Brings items, and the materials and parameters they need, from another project",
                 .inputs = {{"project", "path", "Folder of the other project"},
                            {"items", "table", "Names or IDs there, such as biceps, femur"},
                            {"how",
                             "choice",
                             "A link follows changes in the other project",
                             false,
                             "copy",
                             {"copy", "link"}},
                            {"if_exists",
                             "choice",
                             "What to do with an item of the same name",
                             false,
                             "keep_both",
                             {"keep_both", "replace"}}},
                 .changes_project = true,
                 .command_line = "matrix take one-muscle.matrix biceps",
                 .python = "project.take(path, items)"},
                take_items);
}

}  // namespace matrix
