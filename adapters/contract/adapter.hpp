#pragma once

#include <filesystem>
#include <memory>
#include <string>
#include <vector>

#include "core/commands/command.hpp"
#include "engine/process/process.hpp"

/// The same functions for every outside tool. The window, the command line, and Python reach each tool
/// through them, so a new tool needs one new class, or only a file that describes it.
namespace matrix::adapters {

/// What we say about a tool. What it can do, it says itself, see describe.
struct ToolCard {
    std::string name;
    std::string does;     ///< a few words
    std::string program;  ///< its file name, or a full path
    std::string get;      ///< the command that installs it
    std::string window;   ///< the program with its own window, or empty
    bool needed = false;  ///< by every study
};

/// Everything a tool can do. Each feature has: name, kind, group, help, settings. Each setting has: name,
/// type, unit, standard, limits, choices, help. "also" is a second name of the tool's own, and "asks" says
/// why a feature runs only after a yes.
struct Catalogue {
    std::string tool;
    std::string version;
    std::vector<Json> features;
};

struct Call {
    std::string function;
    Json values = Json::object();  ///< settings, under the tool's own names
    std::string source;            ///< the file to work on, if the function needs one
    std::string target;            ///< the new file, if one is wanted
};

class Adapter {
  public:
    explicit Adapter(ToolCard card) : card_(std::move(card)) {}
    virtual ~Adapter() = default;
    Adapter(const Adapter&) = delete;
    Adapter& operator=(const Adapter&) = delete;

    [[nodiscard]] const ToolCard& card() const { return card_; }
    /// The user's own copy, see link_tool, or else the installed one. E-MISSING says how to get it.
    [[nodiscard]] virtual Outcome<std::filesystem::path> program() const;
    [[nodiscard]] virtual Outcome<std::string> version() const = 0;

    /// Asks the tool. Slow for some, so the others use adapters::catalogue_of, which keeps the answer.
    [[nodiscard]] virtual Outcome<Catalogue> describe() const = 0;
    /// Runs one function of the tool. `feature` is its entry in the catalogue, and all names were checked.
    [[nodiscard]] virtual Outcome<Result> call(const Call& call, const Json& feature,
                                               Progress& progress) const;

    /// Runs the program with its own arguments and waits. Each line it prints goes to `progress`, which can
    /// also end it. The answer holds exit_code, seconds, and the last part of what was printed.
    [[nodiscard]] Outcome<Result> run(const std::vector<std::string>& arguments,
                                      const std::filesystem::path& folder, engine::Seconds limit,
                                      Progress& progress) const;
    /// Opens the tool's own window on a copy of the file, and waits until it is closed. The answer lists the
    /// files that were changed or added beside the copy.
    [[nodiscard]] Outcome<Result> open_window(const std::filesystem::path& file, Progress& progress) const;

    /// The tool's own message, in our form.
    [[nodiscard]] virtual Problem read_error(int exit_code, const std::string& printed) const;

  protected:
    /// Settings that our own environment has and that would confuse the tool.
    [[nodiscard]] virtual std::vector<std::string> environment() const { return {}; }

  private:
    ToolCard card_;
};

/// Runs a program like engine::run_program, tells `progress` each line, and ends it when asked to stop.
Outcome<engine::ProcessResult> run_and_tell(const std::vector<std::string>& command,
                                            const std::filesystem::path& folder,
                                            const std::filesystem::path& log, engine::Seconds limit,
                                            const std::vector<std::string>& environment, Progress& progress);

inline constexpr engine::Seconds kNoLimit{1e9};

}  // namespace matrix::adapters
