#pragma once

#include <filesystem>
#include <map>
#include <string>
#include <vector>

#include "core/commands/command.hpp"

namespace matrix {

/// Anything with its own line in the outline. Its ID never changes, its name can.
struct Item {
    std::string
        id{};  ///< kind and a counted number, such as part-3. The same actions always give the same IDs
    std::string kind{};  ///< part, mesh, material, study, run, view
    std::string name{};
    std::string parent{};  ///< ID, or empty
    std::string file{};    ///< from the project folder, with / as separator
    std::string state{};   ///< ok, warning, missing, out_of_date, running, failed
    std::string note{};    ///< why the state is not ok
    bool suppressed = false;
    std::vector<std::string> tags{};
    Json settings = Json::object();
};

/// Text files of the project before and after one action: only the lines that differ. A missing entry means:
/// no such file.
struct ChangeSet {
    std::map<std::string, std::string> before{};
    std::map<std::string, std::string> after{};
};

struct HistoryLine {
    long number = 0;
    std::string time{};    ///< UTC, ISO 8601
    std::string source{};  ///< window, command line, or python
    Command command{};
    ChangeSet change{};
    bool undone = false;
};

}  // namespace matrix
