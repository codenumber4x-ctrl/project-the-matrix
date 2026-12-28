#pragma once

#include <catch2/catch_test_macros.hpp>
#include <mutex>

#include "core/commands/project_commands.hpp"
#include "core/commands/session.hpp"
#include "core/files/atomic_write.hpp"
#include "tests/config_folder.hpp"

namespace matrix::tests {

/// Puts an item with the given fields. It stands in for commands that belong to other parts, such as
/// ImportFile.
inline Outcome<Result> put_item(Session& session, const Json& inputs, Progress&) {
    const Json& given = inputs.at("fields");
    Item item{
        .id = given.value("id", ""), .kind = given.value("kind", "part"), .name = given.value("name", "")};
    if (item.id.empty()) item.id = session.new_id(item.kind);
    item.parent = given.value("parent", "");
    item.file = given.value("file", "");
    item.state = given.value("state", "");
    item.settings = given.value("settings", Json::object());
    return session.put(item);
}

inline void add_commands_once() {
    static std::once_flag done;
    std::call_once(done, [] {
        // A test of a later layer may have added all commands before.
        if (find_command("NewProject") == nullptr) add_project_commands();
        add_command(
            {.name = "PutItem", .inputs = {{"fields", "table", "Of the item"}}, .changes_project = true},
            put_item);
    });
}

/// A new project in an empty folder, with the user's settings kept apart.
class ProjectOfTest {
  public:
    ProjectOfTest() {
        add_commands_once();
        run("NewProject", {{"path", (folder().parent_path() / "arm").string()}});
    }

    [[nodiscard]] std::filesystem::path folder() const { return config.path() / "arm.matrix"; }
    [[nodiscard]] std::string file(const std::string& name) const {
        const auto text = files::read_all(folder() / name);
        return text ? text.value() : "(no file)";
    }
    void write(const std::string& name, const std::string& text) const {
        std::filesystem::create_directories((folder() / name).parent_path());
        REQUIRE(files::write_safely(folder() / name, text).ok());
    }

    /// For commands that must succeed. Gives the answer.
    Json run(const std::string& name, const Json& inputs = Json::object()) {
        CAPTURE(name, inputs.dump());
        auto result = session.execute({name, inputs});
        if (!result) FAIL(result.problem().code << ": " << result.problem().text);
        warnings = result.value().warnings;
        return result.value().value;
    }
    /// For commands that must fail.
    Problem refused(const std::string& name, const Json& inputs = Json::object()) {
        CAPTURE(name, inputs.dump());
        const auto result = session.execute({name, inputs});
        REQUIRE_FALSE(result.ok());
        return result.problem();
    }
    std::string put(const Json& fields) { return run("PutItem", {{"fields", fields}}).at("id"); }
    Item item(const std::string& name) { return session.find(name).value(); }

    ConfigFolder config;
    Session session{"test"};
    std::vector<Problem> warnings;
};

inline const std::string kLift =
    "format: 1\nstudy: lift  # the first one\npart: {name: biceps}\nsteps:\n"
    "  - id: press\n    solver: febio\n    conditions:\n"
    "      - {kind: hold, where: biceps.origin}\n"
    "      - {kind: load, where: hip, value: 20 N}  # in the hand\n    settings: {steps: 5}\n";

/// All text files, to compare two states of a project.
inline std::map<std::string, std::string> all_texts(const std::filesystem::path& folder) {
    std::map<std::string, std::string> texts;
    for (const auto& entry : std::filesystem::recursive_directory_iterator(folder)) {
        const auto name = std::filesystem::relative(entry.path(), folder).string();
        if (entry.path().extension() == ".yaml" && !name.starts_with("cache/")) {
            texts[name] = files::read_all(entry.path()).value();
        }
    }
    return texts;
}

}  // namespace matrix::tests
