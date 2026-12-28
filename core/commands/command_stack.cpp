#include <algorithm>
#include <chrono>
#include <format>
#include <new>
#include <ranges>

#include "core/commands/check_inputs.hpp"
#include "core/commands/closest.hpp"
#include "core/commands/handlers.hpp"
#include "core/commands/session_state.hpp"
#include "core/logs/log.hpp"
#include "core/settings/settings.hpp"

namespace matrix {
namespace {

using project::Model;

/// The commands at work on this thread, the innermost last. More than one only with several sessions.
thread_local std::vector<Transaction*> at_work;

struct AtWork {
    explicit AtWork(Transaction& transaction) { at_work.push_back(&transaction); }
    ~AtWork() { at_work.pop_back(); }
    AtWork(const AtWork&) = delete;
    AtWork& operator=(const AtWork&) = delete;
};

}  // namespace

Outcome<std::vector<Problem>> Session::State::prepare(OpenProject& project, bool long_work) {
    std::vector<Problem> notes;
    {
        const std::lock_guard one_at_a_time(change);
        auto found = look_for_changes();
        if (!found) return found;
        notes = std::move(found.value());
        // Long work hands files to other programs, and those read what is on the disk.
        if (long_work && !project.read_only && project.model->files() != project.saved &&
            settings::value_of("saving.before_run") == true) {
            if (const auto done = save(project); !done) return done.problem();
            notes.push_back(
                {"E-CHECK", "The project was saved before this work", "The settings can change this"});
        }
    }
    if (!notes.empty()) tell({"another program", {}});
    return notes;
}

Transaction* Session::State::transaction() const {
    const auto found = std::ranges::find(at_work.rbegin(), at_work.rend(), this, &Transaction::owner);
    return found == at_work.rend() ? nullptr : *found;
}

std::shared_ptr<OpenProject> Session::State::project() const {
    const std::shared_lock lock(guard);
    return open;
}

std::shared_ptr<const Model> Session::State::model() const {
    if (const auto* own = transaction(); own != nullptr && own->open) {
        return {std::shared_ptr<void>(), &own->work};
    }
    const std::shared_lock lock(guard);
    return open ? open->model : nullptr;
}

std::map<std::string, project::State> Session::State::states() const {
    const std::shared_lock lock(guard);
    return open ? open->states : std::map<std::string, project::State>();
}

void Session::State::tell(const ChangeEvent& event) {
    std::map<int, std::function<void(const ChangeEvent&)>> present;
    {
        const std::shared_lock lock(guard);
        present = listeners;
    }
    for (const auto& [token, listener] : present) listener(event);
}

Session::Session(std::string source) : state_(std::make_unique<State>()) {
    state_->source = std::move(source);
}

Session::~Session() {
    if (shared_session() == this) share_session(nullptr);
}

Outcome<Result> Session::execute(const Command& command, Progress* progress) {
    const auto* info = find_command(command.name);
    if (info == nullptr) {
        std::vector<std::string> names;
        for (const auto& known : list_commands()) names.push_back(known.name);
        return Problem{
            "E-INPUT",
            std::format("There is no command \"{}\"{}", command.name, did_you_mean(command.name, names)),
            "Choose from the list of commands"};
    }
    State& state = *state_;
    Progress unwatched;
    Progress& progress_or_none = progress != nullptr ? *progress : unwatched;
    Transaction* outer = state.transaction();
    std::vector<Problem> notes;
    const auto project = state.project();
    if (info->needs_project) {
        if (!project) return kNoProject;
        if (info->changes_project && project->read_only) return *project->read_only;
    }
    // Long work may use files of the project also when it does not need one, such as a run of a study.
    if (project && outer == nullptr && (info->needs_project || info->is_long)) {
        auto found = state.prepare(*project, info->is_long);
        if (!found) return found.problem();
        notes = std::move(found.value());
    }
    // Commands of a moment wait for each other. Long ones go on beside them, and wait only to put their work
    // in.
    const bool in_line = outer == nullptr && info->changes_project && !info->is_long;
    std::unique_lock one_at_a_time(state.change, std::defer_lock);
    if (in_line) one_at_a_time.lock();

    InputContext context;
    const auto model = state.model();
    if (model) {
        context.find = [this](const std::string& name) { return find(name); };
        if (const Json* parameters = yaml::find(model->settings(), {"parameters"}); parameters) {
            context.parameters = *parameters;
        }
    }
    const auto inputs = check_inputs(*info, command.inputs, model ? &context : nullptr);
    if (!inputs) return inputs.problem();
    const Json all_inputs = with_standards(*info, inputs.value());

    if (outer != nullptr) {
        // A command within a command is part of it, and leaves nothing behind when it fails.
        const Transaction before = *outer;
        auto result = handler_of(info->name)(*this, all_inputs, progress_or_none);
        if (!result) *outer = before;
        return result;
    }

    Transaction transaction;
    transaction.owner = state_.get();
    transaction.open = state.project();
    if (transaction.open) {
        transaction.base = transaction.open->model;
        transaction.work = *transaction.base;
    }
    transaction.may_change = info->changes_project;

    const auto begin = std::chrono::steady_clock::now();
    auto result = [&]() -> Outcome<Result> {
        const AtWork here(transaction);
        try {
            return handler_of(info->name)(*this, all_inputs, progress_or_none);
        } catch (const std::filesystem::filesystem_error& error) {
            return Problem{"E-DISK", error.what(), "Check the folder, and whether the disk is full"};
        } catch (const std::bad_alloc&) {
            return Problem{"E-MEMORY", "This computer has too little memory for this", "Use a wider mesh"};
        }
    }();
    std::vector<std::string> different;
    if (result && transaction.changed) {
        if (!in_line) one_at_a_time.lock();
        auto done = state.commit(transaction, {info->name, inputs.value()});
        if (done) {
            different = std::move(done.value());
        } else {
            result = done.problem();
        }
        one_at_a_time.unlock();
    } else if (in_line) {
        one_at_a_time.unlock();
    }
    if (!transaction.new_ids.empty()) {
        const std::unique_lock lock(state.guard);
        for (const auto& id : transaction.new_ids) state.reserved.erase(id);
    }
    const std::chrono::duration<double> seconds = std::chrono::steady_clock::now() - begin;
    const auto level = !result ? LogLevel::fault : transaction.changed ? LogLevel::normal : LogLevel::detail;
    write_log(level, "commands",
              std::format("{} {} in {:.3f} s", info->name, result ? "done" : result.problem().code,
                          seconds.count()));
    if (!different.empty()) state.tell({info->name, different});
    if (result) result.value().warnings.insert(result.value().warnings.begin(), notes.begin(), notes.end());
    return result;
}

Outcome<Result> Session::undo(int steps) { return state_->step(steps, true); }
Outcome<Result> Session::redo(int steps) { return state_->step(steps, false); }

Outcome<Result> Session::State::step(int steps, bool back) {
    if (transaction() != nullptr && transaction()->may_change) return kNotInCommand;
    std::vector<std::string> different;
    std::vector<Problem> notes;
    {
        const std::lock_guard one_at_a_time(change);
        const auto project = this->project();
        if (!project) return kNoProject;
        if (project->read_only) return *project->read_only;
        auto found = look_for_changes();
        if (!found) return found.problem();
        notes = std::move(found.value());
        const auto possible = back ? project->history.undoable() : project->history.redoable();
        if (steps < 1 || static_cast<std::size_t>(steps) > possible.size()) {
            return Problem{"E-INPUT",
                           std::format("{} actions can be {}, not {}", possible.size(),
                                       back ? "undone" : "done again", steps),
                           "Ask for another number of steps"};
        }
        const auto act_at = [&](long place) -> const History::Act& {
            return project->history.acts()[static_cast<std::size_t>(*(possible.rbegin() + place) - 1)];
        };
        // The end of a run is noted by itself. Nobody should have to undo or redo that note on its own.
        const auto is_update = [&](long place) {
            const auto* info = find_command(act_at(place).command.name);
            return info != nullptr && info->is_update;
        };
        const auto all = static_cast<int>(possible.size());
        if (back) {
            const auto wanted = std::views::iota(0, steps);
            while (steps < all && std::ranges::all_of(wanted, is_update) && is_update(steps - 1)) ++steps;
        } else {
            while (steps < all && is_update(steps)) ++steps;
        }
        auto files = project->model->files();
        for (long place = 0; place < steps; ++place) {
            const auto& act = act_at(place);
            if (const auto done = apply(act.changes, back, files); !done) return done.problem();
        }
        auto next = Model::read(files);
        if (!next) return next.problem();
        const auto record = [&](History& history, const Changes&, const auto& after, bool saved) {
            return back ? history.add_undo(steps, after, saved) : history.add_redo(steps, after, saved);
        };
        auto done = install(*project, std::move(next.value()), record);
        if (!done) return done.problem();
        different = std::move(done.value());
    }
    tell({back ? "undo" : "redo", different});
    return Result{.value = {{"steps", steps}}, .warnings = std::move(notes)};
}

}  // namespace matrix
