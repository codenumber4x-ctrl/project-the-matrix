#include "adapters/contract/described.hpp"

#include <unistd.h>

#include <algorithm>
#include <cstdlib>
#include <format>
#include <regex>
#include <sstream>

#include "core/files/atomic_write.hpp"
#include "core/files/scratch.hpp"
#include "core/files/yaml.hpp"

namespace matrix::adapters {
namespace {

namespace fs = std::filesystem;

constexpr engine::Seconds kShort{30};

std::vector<std::string> words_of(const Json& value) {
    std::vector<std::string> words;
    if (value.is_string()) words.push_back(value.get<std::string>());
    if (value.is_array()) {
        for (const auto& word : value)
            words.push_back(word.is_string() ? word.get<std::string>() : word.dump());
    }
    return words;
}

/// A plain name is looked for in $PATH, never in the current folder. "./name" lies beside the description.
fs::path find_program(const std::string& name, const fs::path& folder) {
    if (name.starts_with("./")) return fs::absolute(folder / name).lexically_normal();
    if (name.starts_with('/')) return name;
    const char* path = std::getenv("PATH");
    std::istringstream places(path != nullptr ? path : "");
    for (std::string place; std::getline(places, place, ':');) {
        if (place.starts_with('/') && ::access((fs::path(place) / name).c_str(), X_OK) == 0) {
            return fs::path(place) / name;
        }
    }
    return name;
}

std::string trimmed(const std::string& text) {
    const auto start = text.find_first_not_of(" \t\r\n");
    return start == std::string::npos ? "" : text.substr(start, text.find_last_not_of(" \t\r\n") - start + 1);
}

std::string type_of(std::string word) {
    std::ranges::transform(word, word.begin(),
                           [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    if (word.starts_with("int") || word.starts_with("uint")) return "whole";
    if (word.starts_with("float") || word.starts_with("double") || word == "number") return "number";
    if (word.find("file") != std::string::npos || word.find("path") != std::string::npos) return "path";
    return "text";
}

}  // namespace

std::string commit_of(const fs::path& program) {
    const auto note = files::read_all(program.parent_path().parent_path() / "commit");
    return note ? trimmed(note.value()) : "";
}

Outcome<Description> read_description(const fs::path& folder) {
    const auto file = folder / "plugin.yaml";
    if (!fs::exists(file)) {
        return Problem{"E-NOTFOUND", std::format("There is no plugin.yaml in {}", folder.string()),
                       "Copy plugins/clang-format, and change it"};
    }
    const auto text = files::read_all(file);
    if (!text) return text.problem();
    const auto read = yaml::read(text.value(), file.string());
    if (!read) return read.problem();
    const Json& all = read.value();
    const auto wrong = [&](const std::string& what) {
        return Problem{"E-CONFIG", std::format("{} {}", file.string(), what),
                       "plugins/clang-format/plugin.yaml shows how it is done"};
    };
    if (!all.is_object() || !all.contains("name") || !all["name"].is_string()) return wrong("has no name");
    if (!all.contains("tool") || !all["tool"].is_object()) return wrong("describes no tool");
    const Json& tool = all["tool"];
    for (const auto& [key, ignored] : tool.items()) {
        const auto known = {"does",        "program", "window",   "ask_version",
                            "ask_options", "options", "functions"};
        if (std::ranges::find(known, key) == known.end())
            return wrong(std::format("has an unknown field {}", key));
    }
    if (!tool.contains("program") || !tool["program"].is_string()) return wrong("names no program");
    if (!tool.contains("ask_version")) return wrong("does not say how to ask for the version");

    Description about;
    about.card = {.name = all["name"].get<std::string>(),
                  .does = tool.value("does", ""),
                  .program = find_program(tool["program"].get<std::string>(), folder).string(),
                  .get = {},
                  .window = tool.value("window", ""),
                  .needed = false};
    about.ask_version = words_of(tool["ask_version"]);
    if (tool.contains("ask_options")) about.ask_options = words_of(tool["ask_options"]);
    if (tool.contains("options")) {
        if (!tool["options"].is_array()) return wrong("has options that are not a list");
        for (const auto& option : tool["options"]) {
            if (!option.is_object() || !option.contains("name")) return wrong("has an option without a name");
            about.options.push_back(option);
        }
    }
    if (tool.contains("functions")) {
        if (!tool["functions"].is_object()) return wrong("has functions that are not listed by name");
        for (const auto& [name, function] : tool["functions"].items()) {
            if (!function.is_object() || !function.contains("arguments")) {
                return wrong(std::format("does not name the arguments of {}", name));
            }
            about.functions.push_back({name, function.value("does", ""), words_of(function["arguments"])});
        }
    }
    return about;
}

std::vector<Json> read_options(const std::string& help) {
    // "  -a, --name=<type>  - what it does", "--name TYPE", "--name=TYPE", and "--name" for a flag
    static const std::regex option(
        R"(^\s+(?:-\w+,\s*)?--([A-Za-z][\w-]*)(?:\[?[= ](?:<([^>]+)>|([A-Z][A-Z_]+)(?::[A-Z]+)?)\]?)?(.*)$)");
    static const std::regex choice(R"(^\s+=([\w.-]+)\s+-\s.*$)");  // as LLVM's tools list the values
    std::vector<Json> found;
    std::istringstream lines(help);
    for (std::string line; std::getline(lines, line);) {
        std::smatch part;
        if (std::regex_match(line, part, option)) {
            const std::string type = part[2].matched ? part[2].str() : part[3].str();
            std::string text = trimmed(part[4].str());
            if (text.starts_with("- ")) text = text.substr(2);
            found.push_back({{"name", part[1].str()},
                             {"type", type.empty() ? "flag" : type_of(type)},
                             {"standard", nullptr},
                             {"help", text}});
        } else if (!found.empty() && std::regex_match(line, part, choice)) {
            found.back()["choices"].push_back(part[1].str());
        } else if (!found.empty() && line.starts_with("        ") && !trimmed(line).starts_with('-')) {
            auto& text = found.back()["help"].get_ref<std::string&>();
            text += (text.empty() ? "" : " ") + trimmed(line);
        }
    }
    return found;
}

Outcome<std::string> DescribedTool::ask(const std::vector<std::string>& arguments) const {
    const auto path = program();
    if (!path) return path.problem();
    const auto scratch = files::ScratchFolder::make();
    if (!scratch) return scratch.problem();
    std::vector<std::string> command{path.value().string()};
    command.insert(command.end(), arguments.begin(), arguments.end());
    const auto log = scratch.value().path() / "printed.txt";
    const auto run = engine::run_program(command, scratch.value().path(), log, kShort);
    if (!run) return run.problem();
    const auto printed = files::read_all(log);
    if (!printed) return printed.problem();
    if (run.value().exit_code != 0) return read_error(run.value().exit_code, printed.value());
    return printed;
}

Outcome<std::string> DescribedTool::version() const {
    const auto printed = ask(about_.ask_version.empty() ? about_.ask_options : about_.ask_version);
    if (!printed) return printed.problem();
    if (!about_.ask_version.empty()) return trimmed(printed.value().substr(0, printed.value().find('\n')));
    const auto commit = commit_of(program().value());
    return commit.empty() ? "unknown" : commit;
}

Outcome<Catalogue> DescribedTool::describe() const {
    auto known = version();
    if (!known) return known.problem();
    auto settings = about_.options;
    if (settings.empty() && !about_.ask_options.empty()) {
        const auto printed = ask(about_.ask_options);
        if (!printed) return printed.problem();
        settings = read_options(printed.value());
    }
    Catalogue all{.tool = card().name, .version = known.value(), .features = {}};
    for (const auto& one : about_.functions) {
        all.features.push_back({{"name", one.name},
                                {"kind", "function"},
                                {"group", card().name},
                                {"help", one.does},
                                {"settings", settings}});
    }
    return all;
}

Outcome<Result> DescribedTool::call(const Call& call, const Json&, Progress& progress) const {
    const auto function = std::ranges::find(about_.functions, call.function, &Description::Function::name);
    if (function == about_.functions.end()) return Problem{"E-NOTFOUND", "No such function", "See the list"};
    std::vector<std::string> arguments;
    bool names_target = false;
    for (const auto& word : function->arguments) {
        if (word == "{settings}") {
            for (const auto& [name, value] : call.values.items()) {
                if (value.is_boolean()) {
                    if (value.get<bool>()) arguments.push_back("--" + name);
                } else {
                    arguments.push_back(std::format(
                        "--{}={}", name, value.is_string() ? value.get<std::string>() : value.dump()));
                }
            }
            continue;
        }
        std::string filled = word;
        for (const auto& [mark, path] : {std::pair("{source}", call.source), {"{target}", call.target}}) {
            const auto at = filled.find(mark);
            if (at == std::string::npos) continue;
            if (path.empty()) {
                return Problem{
                    "E-INPUT",
                    std::format("{} needs a {} file", call.function, std::string_view(mark).substr(1, 6)),
                    "Give its path"};
            }
            names_target = names_target || std::string_view(mark) == "{target}";
            filled.replace(at, std::string_view(mark).size(), fs::absolute(path).string());
        }
        arguments.push_back(filled);
    }
    // Some tools leave extra files in the folder they run in, so they get one of their own.
    const auto scratch = files::ScratchFolder::make();
    if (!scratch) return scratch.problem();
    auto done = run(arguments, scratch.value().path(), kNoLimit, progress);
    if (!done) return done;
    Json files = Json::array();
    if (!call.target.empty()) {
        if (!names_target) {
            if (done.value().value["text_was_cut"].get<bool>()) {
                return Problem{
                    "E-TOOL", std::format("{} printed too much to keep", card().name),
                    "Describe the function with {target}, so that the tool writes the file itself"};
            }
            const auto written =
                files::write_safely(call.target, done.value().value["text"].get<std::string>());
            if (!written) return written.problem();
            done.value().value.erase("text");
        }
        if (!fs::exists(call.target)) {
            return Problem{"E-TOOL", std::format("{} ended without writing {}", card().name, call.target),
                           "Read its messages"};
        }
        files.push_back(call.target);
    }
    done.value().value["files"] = files;
    return done;
}

}  // namespace matrix::adapters
