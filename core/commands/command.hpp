#pragma once

#include <atomic>
#include <functional>
#include <nlohmann/json.hpp>
#include <string>
#include <vector>

#include "core/errors/outcome.hpp"

namespace matrix {

using Json = nlohmann::ordered_json;

/// One action. The window, the command line, and Python all send the same ones.
struct Command {
    std::string name{};            ///< as in docs/modules/commands.md, for example RenameItem
    Json inputs = Json::object();  ///< by name. Quantities are text with a unit, such as "2 mm"
};

/// One input of a command. Forms, help texts, and checks are made from it.
struct InputInfo {
    std::string name{};
    std::string kind{};  ///< text, path, paths, item, items, whole, number, flag, choice, table, or a
                         ///< dimension of units/parse.hpp
    std::string help{};
    bool required = true;
    Json standard = nullptr;             ///< value when it is left out
    std::vector<std::string> choices{};  ///< for the kind choice
};

struct CommandInfo {
    std::string name{};
    std::string group{};  ///< heading in docs/modules/commands.md
    std::string label{};  ///< text on a button
    std::string help{};   ///< one sentence
    std::vector<InputInfo> inputs{};
    bool needs_project = true;
    bool changes_project = false;  ///< then it can be undone, and it is written in the history
    bool is_update = false;        ///< it only notes what has happened, so Undo goes on to the action before
    bool is_long = false;          ///< the window then runs it beside itself, with progress and Cancel
    std::string command_line{};    ///< as planned, for example: matrix rename ITEM NAME
    std::string python{};          ///< as planned, for example: item.rename(name)
};

/// How a long command reports, and how it is asked to end. Safe to use from another thread.
struct Progress {
    std::function<void(double share, const std::string& text)>
        tell;  ///< share from 0 to 1, below 0 when unknown
    std::atomic<bool> stop{false};
};

struct Result {
    Json value = Json::object();      ///< the answer, in SI units
    std::vector<Problem> warnings{};  ///< it worked, but the user should know this
};

}  // namespace matrix
