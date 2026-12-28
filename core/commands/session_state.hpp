#pragma once

#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <set>
#include <shared_mutex>

#include "core/commands/history.hpp"
#include "core/commands/session.hpp"
#include "core/files/lock.hpp"
#include "core/project/project_io.hpp"

namespace matrix {

/// One project while it is open.
struct OpenProject {
    std::filesystem::path folder;
    std::optional<files::Lock> lock{};
    std::optional<Problem> read_only{};  ///< why nothing can be changed
    std::shared_ptr<const project::Model> model;
    std::map<std::string, project::State> states{};
    History history;
    std::size_t opened_at = 0;  ///< events in the history when it was opened
    project::Texts saved{};     ///< what the files on the disk hold
    project::Stamps stamps{};
};

/// What one command changes, until it has succeeded. Other threads do not see it before.
struct Transaction {
    const void* owner = nullptr;  ///< the State of its session
    std::shared_ptr<OpenProject> open;
    std::shared_ptr<const project::Model> base;
    project::Model work{};
    bool may_change = false;
    bool changed = false;
    bool wrote_project_file = false;
    std::size_t returns_to = 0;     ///< as in History::Act
    std::set<std::string> items{};  ///< put or removed
    std::set<std::string> files{};  ///< written or removed
    std::set<std::string> read{};
    std::vector<std::string> new_ids{};
    std::filesystem::file_time_type started = std::filesystem::file_time_type::clock::now();
};

struct Session::State {
    std::string source{};
    std::mutex change;  ///< held while a change is made, so that changes come one after the other
    mutable std::shared_mutex guard;  ///< of all below, and of the parts of OpenProject. Never held for long
    std::shared_ptr<OpenProject> open;
    std::set<std::string> reserved{};  ///< IDs given to commands that are still at work
    std::map<int, std::function<void(const ChangeEvent&)>> listeners;
    int next_token = 1;

    /// Of the command that runs on this thread, or null.
    [[nodiscard]] Transaction* transaction() const;
    [[nodiscard]] std::shared_ptr<const project::Model> model() const;
    [[nodiscard]] std::shared_ptr<OpenProject> project() const;
    [[nodiscard]] std::map<std::string, project::State> states() const;
    void tell(const ChangeEvent& event);

    /// Undo and redo.
    Outcome<Result> step(int steps, bool back);
    /// Before a command: looks for changes from outside, and saves if long work follows.
    Outcome<std::vector<Problem>> prepare(OpenProject& project, bool long_work);

    using Recorder = std::function<std::string(History&, const Changes&,
                                               const std::map<std::string, std::string>&, bool saved)>;
    /// Writes a change in the history and in the files, and then makes it visible. The caller holds `change`.
    /// Gives the IDs of the items that differ, or project if only something else did.
    Outcome<std::vector<std::string>> install(OpenProject& open, project::Model next, const Recorder& record);
    Outcome<std::vector<std::string>> commit(Transaction& change, const Command& command);
    /// Takes in what another program, such as a text editor or Git, wrote. The caller holds `change`.
    Outcome<std::vector<Problem>> take_in(OpenProject& open, const project::Texts& disk);
    Outcome<std::vector<Problem>> look_for_changes();
    Outcome<std::vector<Problem>> load(OpenProject& open, bool crashed);
    Outcome<files::Written> save(OpenProject& open);
};

inline const Problem kNoProject{"E-INPUT", "No project is open",
                                "Open a project, or make one with NewProject"};
inline const Problem kNotInCommand{"E-INPUT", "The project can only be changed by a command that says so",
                                   "Send a command from the list of commands"};

/// For commands that need more than the public functions, such as SaveProject.
struct Inside {
    static Session::State& of(Session& session) { return *session.state_; }
};

/// Adds items for studies, materials, and devices that have only a file so far.
void add_items_for_files(project::Model& model);

}  // namespace matrix
