#pragma once

#include <filesystem>
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "core/commands/command.hpp"
#include "core/project/project.hpp"

namespace matrix {

class Session;

/// What a command does. It reads through the session, and changes the project only through put, remove, and
/// write_text.
using Handler = std::function<Outcome<Result>(Session&, const Json& inputs, Progress&)>;

/// Adds a command. A name that exists already is a mistake in our code. Tools and plugins add theirs here.
void add_command(CommandInfo info, Handler handler);
[[nodiscard]] const std::vector<CommandInfo>& list_commands();
[[nodiscard]] const CommandInfo* find_command(const std::string& name);

/// What changed, for the outline and the views.
struct ChangeEvent {
    std::string command;             ///< its name, or undo, redo, open, close
    std::vector<std::string> items;  ///< IDs. Empty: read everything again
};

/// One open project, or none, and the only way to change it. Any thread may call it. Listeners are called
/// on the thread that made the change.
class Session {
  public:
    explicit Session(std::string source);  ///< window, command line, or python
    ~Session();
    Session(const Session&) = delete;
    Session& operator=(const Session&) = delete;

    /// Checks the inputs, does the action, writes it in the history, and tells the listeners.
    [[nodiscard]] Outcome<Result> execute(const Command& command, Progress* progress = nullptr);
    [[nodiscard]] Outcome<Result> undo(int steps = 1);
    [[nodiscard]] Outcome<Result> redo(int steps = 1);

    [[nodiscard]] Outcome<Result> open(const std::filesystem::path& folder);
    void close();
    [[nodiscard]] bool is_open() const;
    [[nodiscard]] std::filesystem::path folder() const;
    [[nodiscard]] Json settings() const;  ///< of the project: name, description, author, licence, units

    [[nodiscard]] std::vector<Item> items() const;
    /// By ID, or by name when only one item has it.
    [[nodiscard]] Outcome<Item> find(const std::string& id_or_name) const;
    /// A text file of the project, such as studies/lift.yaml, with changes that are not saved yet. Handlers
    /// read such files here and not from the disk, because the user may have chosen to save only on request.
    [[nodiscard]] Outcome<std::string> text(const std::string& file) const;
    [[nodiscard]] std::vector<Problem> problems() const;
    [[nodiscard]] std::vector<HistoryLine> history() const;
    [[nodiscard]] bool can_undo() const;
    [[nodiscard]] bool can_redo() const;

    int subscribe(std::function<void(const ChangeEvent&)> listener);
    void unsubscribe(int token);

    // For handlers only, on the thread that called the handler.
    [[nodiscard]] std::string new_id(const std::string& kind);
    [[nodiscard]] Outcome<Result> put(const Item& item);  ///< adds it, or replaces the one with its ID
    [[nodiscard]] Outcome<Result> remove(const std::string& id);
    [[nodiscard]] Outcome<Result> write_text(const std::string& file,
                                             const std::string& text);  ///< a study, for example

  private:
    struct State;
    friend struct Inside;  ///< the commands of the core itself
    std::unique_ptr<State> state_;
};

/// A run of the open project by its ID or name. A study stands for its last run.
[[nodiscard]] Outcome<Item> find_run(const Session& session, const std::string& name);

/// The session that `import matrix` uses inside the window, so that the shell acts on the open project.
void share_session(Session* session);
[[nodiscard]] Session* shared_session();

}  // namespace matrix
