#include "core/commands/session.hpp"

#include <unistd.h>

#include <algorithm>
#include <format>

#include "core/commands/closest.hpp"
#include "core/commands/session_state.hpp"
#include "core/files/contains.hpp"
#include "core/files/fingerprint.hpp"

namespace matrix {
namespace {

using project::kProjectFile;
using project::Model;

Item as_shown(const project::Entry& entry, const std::map<std::string, project::State>& states) {
    Item item = entry.item;
    if (const auto found = states.find(item.id); found != states.end()) {
        item.state = found->second.state;
        item.note = found->second.note;
    }
    return item;
}

Outcome<Item> find_in(const Model& model, const std::map<std::string, project::State>& states,
                      const std::string& id_or_name) {
    if (const auto* entry = model.find(id_or_name)) return as_shown(*entry, states);
    std::vector<const project::Entry*> same_name;
    std::vector<std::string> known;
    for (const auto& entry : model.entries()) {
        if (entry->item.name == id_or_name) same_name.push_back(entry.get());
        known.push_back(entry->item.name);
        known.push_back(entry->item.id);
    }
    if (same_name.size() == 1) return as_shown(*same_name.front(), states);
    if (same_name.empty()) {
        return Problem{"E-NOTFOUND",
                       std::format("There is no item \"{}\"{}", id_or_name, did_you_mean(id_or_name, known)),
                       "Choose from the list of items"};
    }
    std::string ids;
    for (const auto* entry : same_name) ids += (ids.empty() ? "" : ", ") + entry->item.id;
    return Problem{"E-INPUT",
                   std::format("{} items are called \"{}\": {}", same_name.size(), id_or_name, ids),
                   "Use the ID"};
}

/// Names inside the project, with / between folders.
bool is_inside(const std::string& file) {
    const auto path = std::filesystem::path(file).lexically_normal();
    return !file.empty() && !path.is_absolute() && path == std::filesystem::path(file) &&
           *path.begin() != "..";
}

}  // namespace

Outcome<Result> Session::open(const std::filesystem::path& path) {
    State& state = *state_;
    if (state.transaction() != nullptr && state.transaction()->may_change) return kNotInCommand;
    std::vector<Problem> notes;
    const auto project = std::make_shared<OpenProject>();
    std::error_code failed;
    auto folder = std::filesystem::weakly_canonical(path, failed);
    if (folder.filename() == kProjectFile) folder = folder.parent_path();
    if (!std::filesystem::exists(folder / kProjectFile, failed)) {
        return Problem{"E-NOTFOUND", std::format("There is no project in {}", path.string()),
                       "Choose a folder that holds a project.yaml, or make one with NewProject"};
    }
    {
        const std::lock_guard one_at_a_time(state.change);
        const auto text = files::read_all(folder / kProjectFile);
        if (!text) return text.problem();
        if (const auto readable = Model::read({{kProjectFile, text.value()}}); !readable)
            return readable.problem();
        const long format = project::format_of(text.value());
        if (format < project::kFormat) {
            const auto upgraded = project::upgrade(folder);
            if (!upgraded) return upgraded.problem();
            notes.push_back({"E-VERSION",
                             std::format("This project has an older format. {} is a copy in the present one",
                                         upgraded.value().string()),
                             "Go on with the copy. The old folder was not changed"});
            folder = upgraded.value();
        }
        project->folder = folder;
        if (format > project::kFormat) {
            project->read_only =
                Problem{"E-VERSION", "This project was made with a newer version, so it can only be read",
                        "Update The Matrix to change it"};
        } else if (::access(folder.c_str(), W_OK) != 0) {
            project->read_only =
                Problem{"E-DISK", "You may not write in this folder, so the project can only be read",
                        "Copy it to a folder of your own to change it"};
        }
        if (project->read_only) notes.push_back(*project->read_only);
        const auto present = state.project();
        const bool again = present && present->folder == folder;
        if (again) return Result{.value = {{"folder", folder.string()}}, .warnings = {}};
        bool crashed = false;
        if (!project->read_only) {
            auto lock = files::Lock::take(folder / ".lock", state.source);
            if (!lock) return lock.problem();
            crashed = lock.value().was_left_behind();
            project->lock.emplace(std::move(lock.value()));
        }
        auto loaded = state.load(*project, crashed);
        if (!loaded) return loaded.problem();
        notes.insert(notes.end(), loaded.value().begin(), loaded.value().end());
        project->states = project::find_states(folder, *project->model);
        project->stamps = project::stamps_of(folder, project->saved);
        project->opened_at = project->history.events().size();
        const std::unique_lock lock(state.guard);
        state.open = project;
        state.reserved.clear();
    }
    project::remember_project(folder);
    state.tell({"open", {}});
    return Result{.value = {{"folder", folder.string()}}, .warnings = std::move(notes)};
}

void Session::close() {
    {
        const std::lock_guard one_at_a_time(state_->change);
        const std::unique_lock lock(state_->guard);
        if (!state_->open) return;
        state_->open.reset();
    }
    state_->tell({"close", {}});
}

bool Session::is_open() const { return state_->project() != nullptr; }

std::filesystem::path Session::folder() const {
    const auto project = state_->project();
    return project ? project->folder : std::filesystem::path();
}

Json Session::settings() const {
    const auto model = state_->model();
    return model ? model->settings() : Json::object();
}

std::vector<Item> Session::items() const {
    std::vector<Item> items;
    const auto model = state_->model();
    if (!model) return items;
    const auto states = state_->states();
    for (const auto& entry : model->entries()) items.push_back(as_shown(*entry, states));
    return items;
}

Outcome<Item> Session::find(const std::string& id_or_name) const {
    const auto model = state_->model();
    if (!model) return kNoProject;
    return find_in(*model, state_->states(), id_or_name);
}

Outcome<Item> find_run(const Session& session, const std::string& name) {
    auto found = session.find(name);
    if (!found || found.value().kind == "run") return found;
    std::optional<Item> last;
    for (auto& item : session.items()) {
        if (item.kind == "run" && item.parent == found.value().id) last = std::move(item);
    }
    if (last) return *last;
    return Problem{"E-NOTFOUND", std::format("There is no run of {}", found.value().name),
                   "Run the study first, or give the name of a run"};
}

Outcome<std::string> Session::text(const std::string& file) const {
    const auto model = state_->model();
    if (!model) return kNoProject;
    if (auto* own = state_->transaction()) own->read.insert(file);
    if (file == kProjectFile) return model->project_text();
    if (const auto* text = model->text(file)) return *text;
    if (const auto* entry = model->with_file(file);
        entry != nullptr && entry->item.settings.contains("link")) {
        return files::read_all(project::place_of(folder(), file));
    }
    return Problem{"E-NOTFOUND", std::format("The project has no text file {}", file), "Check the name"};
}

std::vector<Problem> Session::problems() const {
    std::vector<Problem> problems;
    for (const auto& item : items()) {
        if (item.suppressed || item.state == "ok" || item.state == "running") continue;
        const auto text = std::format("{}: {}", item.name, item.note.empty() ? item.state : item.note);
        if (item.state == "missing") {
            problems.push_back({"E-NOTFOUND", text, "Search for it with FindMissingFiles"});
        } else if (item.state == "out_of_date") {
            problems.push_back({"E-CHECK", text, "Make it again when you need it"});
        } else if (item.kind == "run") {
            problems.push_back({"E-CHECK", text, "Look at the run"});
        } else {
            problems.push_back({"E-CONFIG", text, "Correct it, or undo the change"});
        }
    }
    return problems;
}

std::vector<HistoryLine> Session::history() const {
    const std::shared_lock lock(state_->guard);
    return state_->open ? state_->open->history.lines() : std::vector<HistoryLine>();
}

bool Session::can_undo() const {
    const std::shared_lock lock(state_->guard);
    return state_->open && !state_->open->read_only && !state_->open->history.undoable().empty();
}

bool Session::can_redo() const {
    const std::shared_lock lock(state_->guard);
    return state_->open && !state_->open->read_only && !state_->open->history.redoable().empty();
}

int Session::subscribe(std::function<void(const ChangeEvent&)> listener) {
    const std::unique_lock lock(state_->guard);
    state_->listeners.emplace(state_->next_token, std::move(listener));
    return state_->next_token++;
}

void Session::unsubscribe(int token) {
    std::function<void(const ChangeEvent&)> gone;  // it is destroyed after the lock is free
    const std::unique_lock lock(state_->guard);
    const auto found = state_->listeners.find(token);
    if (found == state_->listeners.end()) return;
    gone = std::move(found->second);
    state_->listeners.erase(found);
}

std::string Session::new_id(const std::string& kind) {
    auto* own = state_->transaction();
    long number = own != nullptr ? own->work.counted(kind) : 0;
    const std::unique_lock lock(state_->guard);
    if (state_->open) number = std::max(number, state_->open->model->counted(kind));
    std::string id;
    do {
        id = std::format("{}-{}", kind, ++number);
    } while (state_->reserved.contains(id));
    if (own != nullptr) {
        state_->reserved.insert(id);
        own->new_ids.push_back(id);
    }
    return id;
}

Outcome<Result> Session::put(const Item& item) {
    auto* own = state_->transaction();
    if (own == nullptr || !own->may_change) return kNotInCommand;
    const bool is_link = item.settings.contains("link");
    if (item.id.empty() || item.kind.empty() || (!item.file.empty() && !is_link && !is_inside(item.file))) {
        return Problem{
            "E-INPUT",
            std::format("An item needs an ID, a kind, and a file inside the project, not \"{}\"", item.file),
            "Copy the file into the project first"};
    }
    Item wanted = item;
    if (wanted.name.empty()) wanted.name = wanted.id;
    std::string sha256;
    const auto states = state_->states();
    if (const auto* old = own->work.find(item.id)) {
        // What was only shown, such as a missing file, is not to be written down.
        const auto shown = states.find(item.id);
        if (shown != states.end() && shown->second.state == item.state && shown->second.note == item.note) {
            wanted.state = old->item.state;
            wanted.note = old->item.note;
        }
        if (old->item.file == item.file) sha256 = old->sha256;
    }
    if (item.file.starts_with("geometry/") || is_link) {
        const auto place = project::place_of(own->open->folder, item.file);
        std::error_code failed;
        const auto time = std::filesystem::last_write_time(place, failed);
        const bool is_new = sha256.empty() || is_link || time >= own->started - std::chrono::seconds(1);
        if (!failed && is_new && std::filesystem::is_regular_file(place, failed)) {
            const auto found = files::fingerprint(place);
            if (!found) return found.problem();
            sha256 = found.value();
        }
    }
    own->work.put(wanted, sha256);
    own->items.insert(item.id);
    own->changed = true;
    return Result{.value = {{"id", item.id}}, .warnings = {}};
}

Outcome<Result> Session::remove(const std::string& id) {
    auto* own = state_->transaction();
    if (own == nullptr || !own->may_change) return kNotInCommand;
    if (own->work.find(id) == nullptr) {
        return Problem{"E-NOTFOUND", std::format("There is no item \"{}\"", id),
                       "Choose from the list of items"};
    }
    // Meshes of a part and runs of a study go with it. Their files stay, so that undo can bring them back.
    std::vector<std::string> gone{id};
    for (std::size_t i = 0; i < gone.size(); ++i) {
        for (const auto& entry : own->work.entries()) {
            if (entry->item.parent == gone[i] && !holds(gone, entry->item.id)) {
                gone.push_back(entry->item.id);
            }
        }
    }
    for (const auto& each : gone) {
        const std::string file = own->work.find(each)->item.file;
        if (own->work.text(file) != nullptr) {
            own->work.remove_text(file);
            own->files.insert(file);
        }
        own->work.remove(each);
        own->items.insert(each);
    }
    own->changed = true;
    return Result{.value = {{"removed", gone}}, .warnings = {}};
}

Outcome<Result> Session::write_text(const std::string& file, const std::string& text) {
    auto* own = state_->transaction();
    if (own == nullptr || !own->may_change) return kNotInCommand;
    if (!is_inside(file) || file == kHistoryFile || file == ".lock") {
        return Problem{"E-INPUT", std::format("\"{}\" is no place for a text of the project", file),
                       "Use a name such as studies/lift.yaml"};
    }
    const auto old = file == kProjectFile              ? std::optional(own->work.project_text())
                     : own->work.text(file) != nullptr ? std::optional(*own->work.text(file))
                                                       : std::nullopt;
    if (old == text) return Result{};
    const auto saved = own->open->saved.find(file);
    const bool unsaved = old && (saved == own->open->saved.end() || saved->second != *old);
    if (unsaved && !own->read.contains(file) && !own->files.contains(file)) {
        return Problem{"E-CHECK", std::format("{} has changes that are not saved yet", file),
                       "Save the project first"};
    }
    if (file == kProjectFile) {
        auto files = own->work.files();
        files[file] = text;
        auto next = Model::read(files);
        if (!next) return next.problem();
        own->work = std::move(next.value());
    } else if (project::is_utf8(text)) {
        own->work.set_text(file, text);
    } else {
        return Problem{"E-INPUT", std::format("The text for {} is not UTF-8", file),
                       "Save it as UTF-8 first"};
    }
    own->files.insert(file);
    own->wrote_project_file = own->wrote_project_file || file == kProjectFile;
    own->changed = true;
    return Result{.value = {{"file", file}}, .warnings = {}};
}

}  // namespace matrix
