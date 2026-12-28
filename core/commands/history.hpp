#pragma once

#include <filesystem>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "core/files/atomic_write.hpp"
#include "core/project/model.hpp"
#include "core/project/project.hpp"

namespace matrix {

inline const std::string kHistoryFile = "history.jsonl";

/// Some lines of a file that were replaced by others.
struct Hunk {
    std::size_t line = 0;  ///< in the earlier text, from 0
    std::string before{}, after{};
};

struct FileChange {
    bool existed = true;
    bool exists = true;
    std::vector<Hunk> hunks{};  ///< for a new or deleted file, one with the whole text
};

using Changes = std::map<std::string, FileChange>;

/// Only what differs, so that the history of a large project stays small.
Changes compare(const project::Texts& before, const project::Texts& after);

/// Of each changed file as it is afterwards. Empty for a file that is gone.
std::map<std::string, std::string> fingerprints(const Changes& changes, const project::Texts& after);

/// Changes the texts, or takes the changes back. E-CONFIG if a text is not as expected.
Outcome<files::Written> apply(const Changes& changes, bool back, project::Texts& texts);

/// The history as it is in the file: one line for every action, undo, redo, and save.
class History {
  public:
    struct Act {
        long number = 0;
        std::string time{};
        std::string source{};
        Command command{};
        Changes changes{};
        std::size_t returns_to = 0;  ///< for RevertProject: so many events were there in the saved state
    };
    struct Event {
        enum Kind { act, undo, redo, save } kind = act;
        std::vector<long> numbers{};  ///< of the acts, in the order in which they were changed
        std::map<std::string, std::string>
            after{};        ///< fingerprint of each changed file. Empty: file is gone
        bool saved = true;  ///< false: the files of the project were not written yet
    };

    /// A last line that was cut off by a crash is left out, and `length` tells where it began. E-READ if the
    /// file is damaged elsewhere.
    static Outcome<History> read(const std::string& text);
    [[nodiscard]] std::size_t length() const { return length_; }

    /// Each adds to the history, and gives the line for the file.
    std::string add_act(Act act, const std::map<std::string, std::string>& after, bool saved);
    std::string add_undo(int steps, const std::map<std::string, std::string>& after, bool saved);
    std::string add_redo(int steps, const std::map<std::string, std::string>& after, bool saved);
    std::string add_save();

    [[nodiscard]] const std::vector<Act>& acts() const { return acts_; }
    [[nodiscard]] const std::vector<Event>& events() const { return events_; }
    /// Acts that can be undone, the last one at the end. The first act, which made the project, is not among
    /// them.
    [[nodiscard]] std::vector<long> undoable() const;
    [[nodiscard]] const std::vector<long>& redoable() const { return undone_; }
    [[nodiscard]] long next_number() const { return static_cast<long>(acts_.size()) + 1; }

    /// Changes texts from their state after one event to that after another. With `only`, just this file.
    Outcome<files::Written> move(project::Texts& texts, std::size_t from, std::size_t to,
                                 const std::string& only = "") const;
    /// Fingerprints after so many events. Files that are gone are left out.
    [[nodiscard]] std::map<std::string, std::string> files_after(std::size_t events) const;
    /// The last moment since `from` at which a file had this fingerprint, as a number of events.
    [[nodiscard]] std::optional<std::size_t> moment_of(const std::string& name,
                                                       const std::string& fingerprint,
                                                       std::size_t from) const;
    /// How many events have surely reached the files of the project. `crashed`: the last one may not have.
    [[nodiscard]] std::size_t surely_saved(bool crashed) const;
    /// How many events there were at the last save, or 0.
    [[nodiscard]] std::size_t last_save() const;

    [[nodiscard]] std::vector<HistoryLine> lines() const;
    /// A script that makes the same project again, from the first to the last given action.
    [[nodiscard]] std::string as_python(long first, long last) const;

  private:
    std::string add(Event event, Json line);
    void follow(const Event& event);
    [[nodiscard]] std::vector<long> kept_after(std::size_t events) const;

    std::vector<Act> acts_{};
    std::vector<Event> events_{};
    std::vector<long> done_{}, undone_{};
    std::size_t length_ = 0;
};

/// UTC, such as 2026-12-27T12:40:01Z
std::string time_now();

}  // namespace matrix
