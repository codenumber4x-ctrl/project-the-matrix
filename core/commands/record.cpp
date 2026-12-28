// Turns the work of a command into one line of the history and new files, or takes changes in from outside.
#include <fcntl.h>
#include <unistd.h>

#include <algorithm>
#include <cerrno>
#include <cstring>
#include <format>

#include "core/commands/session_state.hpp"
#include "core/files/fingerprint.hpp"
#include "core/settings/settings.hpp"

namespace matrix {
namespace {

using project::kProjectFile;
using project::Model;
using project::Texts;

bool saves_by_itself() { return settings::value_of("saving.mode") != "on_request"; }

Outcome<files::Written> append(const std::filesystem::path& path, const std::string& line) {
    const int file = ::open(path.c_str(), O_WRONLY | O_CREAT | O_APPEND | O_CLOEXEC, 0644);
    const auto count = file < 0 ? -1 : ::write(file, line.data(), line.size());
    const bool done = count == static_cast<ssize_t>(line.size()) && ::fsync(file) == 0;
    const int reason = count >= 0 && !done && errno == 0 ? ENOSPC : errno;
    if (file >= 0) ::close(file);
    if (done) return files::Written{};
    return Problem{"E-DISK", std::format("{} could not be written: {}", path.string(), std::strerror(reason)),
                   "Free space, or choose another folder"};
}

std::vector<std::string> different_items(const Model& before, const Model& after) {
    const auto content = [](const Model& model, const project::Entry& entry) {
        const std::string* text = model.text(entry.item.file);
        return text != nullptr ? std::string_view(*text) : std::string_view();
    };
    std::vector<std::string> ids;
    for (const auto& entry : after.entries()) {
        const auto* old = before.find(entry->item.id);
        if (old == nullptr || old->text != entry->text || content(before, *old) != content(after, *entry)) {
            ids.push_back(entry->item.id);
        }
    }
    for (const auto& entry : before.entries()) {
        if (after.find(entry->item.id) == nullptr) ids.push_back(entry->item.id);
    }
    return ids;
}

Problem changed_meanwhile(const std::string& what) {
    return {"E-LOCKED", std::format("{} was changed while this command was at work", what), "Do it again"};
}

/// A long command began with an earlier state of the project. This puts its changes into the present one.
Outcome<Model> merged(const Transaction& change, const Model& present) {
    if (change.wrote_project_file) return changed_meanwhile(kProjectFile);
    Model next = present;
    for (const auto& id : change.items) {
        const auto *old = change.base->find(id), *now = present.find(id), *wanted = change.work.find(id);
        if (old != now && (old == nullptr || now == nullptr || old->text != now->text))
            return changed_meanwhile(id);
        if (wanted == nullptr) {
            next.remove(id);
        } else {
            next.put(wanted->item, wanted->sha256);
        }
    }
    for (const auto& file : change.files) {
        const auto *old = change.base->text(file), *now = present.text(file),
                   *wanted = change.work.text(file);
        if (old != now && (old == nullptr || now == nullptr || *old != *now)) return changed_meanwhile(file);
        if (wanted == nullptr) {
            next.remove_text(file);
        } else {
            next.set_text(file, *wanted);
        }
    }
    // What the command made from things that have changed since is out of date already.
    std::set<std::string> others;
    for (const auto& entry : next.entries()) {
        if (!change.items.contains(entry->item.id)) others.insert(entry->item.id);
    }
    mark_out_of_date(*change.base, next, others);
    return next;
}

}  // namespace

void add_items_for_files(Model& model) {
    for (const auto& [file, text] : model.files()) {
        const std::string kind = file.starts_with("studies/")     ? "study"
                                 : file.starts_with("materials/") ? "material"
                                 : file.starts_with("devices/")   ? "device"
                                 : file.starts_with("cameras/")   ? "camera"
                                 : file.starts_with("regions/")   ? "region"
                                                                  : "";
        if (kind.empty() || model.with_file(file) != nullptr) continue;
        Item item{.id = std::format("{}-{}", kind, model.counted(kind) + 1), .kind = kind, .file = file};
        item.name = std::filesystem::path(file).stem().string();
        if (const auto content = yaml::read(text, file)) {
            const Json* name =
                yaml::find(content.value(), {kind == "study" || kind == "region" ? kind : "name"});
            if (name != nullptr && name->is_string()) item.name = name->get<std::string>();
        }
        model.put(std::move(item), "");
    }
}

Outcome<std::vector<std::string>> Session::State::install(OpenProject& project, Model next,
                                                          const Recorder& record) {
    next.count_ids();
    const Texts before = project.model->files(), after = next.files();
    const auto changes = compare(before, after);
    const bool write_now = saves_by_itself();
    const auto history_file = project.folder / kHistoryFile;
    const auto length = project.history.length();
    std::string line;
    {
        const std::unique_lock lock(guard);
        line = record(project.history, changes, fingerprints(changes, after), write_now);
    }
    // The history comes first. After a crash between the two, the next start finishes the files from it.
    auto done = append(history_file, line);
    if (done && write_now) done = project::write_texts(project.folder, project.saved, after);
    if (!done) {
        std::error_code ignored;
        std::filesystem::resize_file(history_file, length, ignored);
        const auto text = files::read_all(history_file);
        auto old = History::read(text ? text.value().substr(0, length) : "");
        const std::unique_lock lock(guard);
        if (old) project.history = std::move(old.value());
        return done.problem();
    }
    auto different = different_items(*project.model, next);
    auto states = project::find_states(project.folder, next);
    {
        const std::unique_lock lock(guard);
        project.model = std::make_shared<const Model>(std::move(next));
        project.states = std::move(states);
        if (write_now) project.saved = after;
    }
    if (write_now) project.stamps = project::stamps_of(project.folder, project.saved);
    project::autosave(project.folder, after);
    if (different.empty()) different.emplace_back("project");
    return different;
}

Outcome<std::vector<std::string>> Session::State::commit(Transaction& change, const Command& command) {
    OpenProject& present = *change.open;
    if (project() != change.open) {
        return Problem{"E-LOCKED", "The project was closed while this command was at work",
                       "Open it and do it again"};
    }
    auto together = present.model == change.base ? Outcome<Model>(std::move(change.work))
                                                 : merged(change, *present.model);
    if (!together) return together.problem();
    Model next = std::move(together.value());
    add_items_for_files(next);
    mark_out_of_date(*present.model, next, change.items);
    if (next.files() == present.model->files()) return std::vector<std::string>();
    return install(
        present, std::move(next),
        [&](History& history, const Changes& changes, const auto& after, bool saved) {
            return history.add_act(
                {.source = source, .command = command, .changes = changes, .returns_to = change.returns_to},
                after, saved);
        });
}

Outcome<files::Written> Session::State::save(OpenProject& project) {
    const Texts now = project.model->files();
    if (auto done = project::write_texts(project.folder, project.saved, now); !done) return done;
    std::string line;
    {
        const std::unique_lock lock(guard);
        project.saved = now;
        if (project.history.last_save() != project.history.events().size()) line = project.history.add_save();
    }
    project.stamps = project::stamps_of(project.folder, project.saved);
    return line.empty() ? files::Written{} : append(project.folder / kHistoryFile, line);
}

Outcome<std::vector<Problem>> Session::State::take_in(OpenProject& project, const Texts& disk) {
    std::vector<Problem> notes;
    std::set<std::string> names;
    for (const auto& [name, change] : compare(project.saved, disk)) names.insert(name);
    if (names.empty()) return notes;
    {
        const std::unique_lock lock(guard);
        project.saved = disk;
    }
    for (const auto& name : names) {
        Texts files = project.model->files();
        const bool gone = !disk.contains(name);
        const auto* entry = gone ? project.model->with_file(name) : nullptr;
        if (gone) {
            files.erase(name);
        } else {
            files[name] = disk.at(name);
        }
        auto next = Model::read(files);
        if (!next) return next.problem();
        if (entry != nullptr) next.value().remove(entry->item.id);
        add_items_for_files(next.value());
        mark_out_of_date(*project.model, next.value(), {});
        if (next.value().files() == project.model->files()) continue;
        const Command command = gone ? Command{"DeleteItem", {{"item", entry ? entry->item.id : name}}}
                                     : Command{"SetValue", {{"item", name}, {"value", disk.at(name)}}};
        const auto done = install(
            project, std::move(next.value()),
            [&](History& history, const Changes& changes, const auto& after, bool saved) {
                return history.add_act({.source = "another program", .command = command, .changes = changes},
                                       after, saved);
            });
        if (!done) return done.problem();
        notes.push_back({"E-CHECK",
                         std::format("{} was {} outside The Matrix", name, gone ? "removed" : "changed"),
                         "It is in the history, so it can be undone"});
    }
    return notes;
}

Outcome<std::vector<Problem>> Session::State::look_for_changes() {
    const auto project = this->project();
    if (!project || project->read_only) return std::vector<Problem>();
    if (project::stamps_of(project->folder, project->saved) == project->stamps) return std::vector<Problem>();
    std::set<std::string> known;
    for (const auto& [name, text] : project->saved) known.insert(name);
    const auto disk = project::read_texts(project->folder, known);
    if (!disk) return disk.problem();
    auto notes = take_in(*project, disk.value());
    if (!notes) return notes;
    project->stamps = project::stamps_of(project->folder, project->saved);
    return notes;
}

Outcome<std::vector<Problem>> Session::State::load(OpenProject& project, bool crashed) {
    std::vector<Problem> notes;
    const auto history_file = project.folder / kHistoryFile;
    const auto begin_again = [&](const Problem& problem) {
        std::error_code ignored;
        std::filesystem::rename(history_file, project.folder / ("history-damaged-" + time_now() + ".jsonl"),
                                ignored);
        project.history = {};
        auto more = load(project, false);
        if (!more) return more;
        more.value().push_back({problem.code, problem.text + ". A new history was begun",
                                "The old one is kept beside it. The project itself is not affected"});
        return more;
    };
    const auto written = files::read_all(history_file);
    const std::string lines = written ? written.value() : "";
    auto from_file = History::read(lines);
    if (!from_file && !project.read_only) return begin_again(from_file.problem());
    if (from_file) project.history = std::move(from_file.value());
    History& history = project.history;

    const auto last = history.files_after(history.events().size());
    std::set<std::string> known;
    for (const auto& [name, fingerprint] : last) known.insert(name);
    const auto disk = project::read_texts(project.folder, known);
    if (!disk) return disk.problem();
    if (history.events().empty() || project.read_only) {
        auto model = Model::read(disk.value());
        if (!model) return model.problem();
        project.saved = disk.value();
        project.model = std::make_shared<const Model>(std::move(model.value()));
        if (project.read_only) return notes;
        const Changes all = compare({}, disk.value());
        const Command begin{"OpenProject", {{"name", project.model->settings().value("name", Json(""))}}};
        const auto line = history.add_act({.source = source, .command = begin, .changes = all},
                                          fingerprints(all, disk.value()), true);
        if (const auto done = files::write_safely(history_file, line); !done) return done.problem();
        return notes;
    }
    if (history.length() < lines.size()) {
        std::error_code ignored;
        std::filesystem::resize_file(history_file, history.length(), ignored);
    }

    // The history tells what each file should hold. A file may be behind, because the program was stopped or
    // the user did not save. Or another program changed it.
    const std::size_t end = history.events().size(), safe = history.surely_saved(crashed);
    Texts expected, behind;
    for (const auto& [name, text] : disk.value()) known.insert(name);
    for (const auto& name : known) {
        const auto found = disk.value().find(name);
        const std::string now = found == disk.value().end() ? "" : files::fingerprint_of(found->second);
        const auto wanted = last.find(name);
        if (now == (wanted == last.end() ? "" : wanted->second)) {
            if (!now.empty()) expected[name] = behind[name] = found->second;
            continue;
        }
        const auto moment = history.moment_of(name, now, safe);
        Texts file;
        if (moment && !now.empty()) file[name] = behind[name] = found->second;
        if (const auto moved = history.move(file, moment.value_or(0), end, name); !moved) {
            return begin_again(moved.problem());
        }
        if (!moment && file.contains(name)) behind[name] = file[name];
        expected.merge(file);
    }
    auto model = Model::read(expected);
    if (!model) return model.problem();
    project.model = std::make_shared<const Model>(std::move(model.value()));
    project.saved = behind;
    // Files that another program changed are compared with what they held before, so that this can be undone.
    const auto taken = take_in(project, disk.value());
    if (!taken) return taken;
    notes.insert(notes.end(), taken.value().begin(), taken.value().end());
    if (project.saved != project.model->files()) {
        if (saves_by_itself()) {
            const Texts now = project.model->files();
            if (const auto done = project::write_texts(project.folder, project.saved, now); !done) {
                return done.problem();
            }
            project.saved = now;
        } else {
            notes.push_back({"E-CHECK", std::format("Unsaved work was found: {} changes", end - safe),
                             "Save the project to keep it, or go back to the last saved state"});
        }
    }
    return notes;
}

}  // namespace matrix
