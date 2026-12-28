// Several threads, long commands, and commands within commands
#include <atomic>
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>
#include <chrono>
#include <future>
#include <thread>

#include "tests/project_of_test.hpp"

using namespace matrix;
using namespace matrix::tests;
using Catch::Matchers::ContainsSubstring;
using namespace std::chrono_literals;

namespace {

std::atomic<bool> may_finish{false}, has_begun{false};

/// Stands for making a mesh: it takes long, and then puts in what it made.
Outcome<Result> long_work(Session& session, const Json& inputs, Progress& progress) {
    const Item part = session.find(inputs.at("part")).value();
    Item mesh{.id = session.new_id("mesh"), .kind = "mesh", .name = part.name + " mesh", .parent = part.id};
    has_begun = true;
    while (!may_finish) {
        if (progress.stop) return Problem{"E-DECLINED", "Stopped", "Start it again"};
        if (progress.tell) progress.tell(0.5, "half");
        std::this_thread::sleep_for(1ms);
    }
    if (inputs.value("rename", false)) {
        Item renamed = part;
        renamed.name = "new name";
        if (const auto done = session.put(renamed); !done) return done;
    }
    return session.put(mesh);
}

/// Sends two commands. The second one may fail.
Outcome<Result> together(Session& session, const Json& inputs, Progress&) {
    if (const auto done = session.execute({"TagItem", {{"item", inputs.at("part")}, {"tags", "one"}}}); !done)
        return done;
    CHECK(session.find(inputs.at("part")).value().tags.size() == 1);
    const auto second = session.execute({"HalfDone", {{"part", inputs.at("part")}}});
    CHECK_FALSE(second.ok());
    CHECK(session.find(inputs.at("part")).value().suppressed == false);  // the failed one left nothing
    if (inputs.at("fail") == true) return second;
    return Result{};
}

Outcome<Result> half_done(Session& session, const Json& inputs, Progress&) {
    Item part = session.find(inputs.at("part")).value();
    part.suppressed = true;
    static_cast<void>(session.put(part).ok());
    return Problem{"E-TOOL", "It broke", "Try again"};
}

void add_more_commands() {
    add_commands_once();
    static std::once_flag done;
    std::call_once(done, [] {
        const InputInfo part{"part", "item", "Which part"};
        add_command({.name = "LongWork",
                     .inputs = {part, {"rename", "flag", "Also renames it", false}},
                     .changes_project = true,
                     .is_long = true},
                    long_work);
        add_command({.name = "Together",
                     .inputs = {part, {"fail", "flag", "Fails at the end", false, false}},
                     .changes_project = true},
                    together);
        add_command({.name = "HalfDone", .inputs = {part}, .changes_project = true}, half_done);
        add_command({.name = "OnlyLooks", .inputs = {part}}, half_done);
    });
}

}  // namespace

TEST_CASE("the project can be read and changed during long work", "[threads]") {
    add_more_commands();
    ProjectOfTest project;
    project.put({{"name", "biceps"}});
    project.put({{"name", "femur"}});
    may_finish = has_begun = false;
    auto work = std::async(std::launch::async,
                           [&] { return project.session.execute({"LongWork", {{"part", "biceps"}}}); });
    while (!has_begun) std::this_thread::sleep_for(1ms);
    CHECK(project.session.items().size() == 2);  // what is not finished is not shown
    project.run("RenameItem", {{"item", "femur"}, {"name", "thigh"}});
    CHECK(project.put({{"kind", "mesh"}, {"name", "other"}}) == "mesh-2");  // mesh-1 is taken already
    project.run("Undo");
    may_finish = true;
    const auto result = work.get();
    REQUIRE(result.ok());
    CHECK(result.value().value["id"] == "mesh-1");
    CHECK(project.item("biceps mesh").state == "ok");
    CHECK(project.item("thigh").id == "part-2");
    project.run("Undo", {{"steps", 2}});
    CHECK(project.session.items().size() == 2);
    CHECK(project.session.find("femur").ok());
}

TEST_CASE("work on something that changed meanwhile is out of date", "[threads]") {
    add_more_commands();
    ProjectOfTest project;
    project.put({{"name", "biceps"}});
    may_finish = has_begun = false;
    const bool rename = GENERATE(false, true);
    auto work = std::async(std::launch::async, [&] {
        return project.session.execute({"LongWork", {{"part", "biceps"}, {"rename", rename}}});
    });
    while (!has_begun) std::this_thread::sleep_for(1ms);
    project.run("SetValue", {{"item", "biceps.units"}, {"value", "cm"}});
    may_finish = true;
    const auto result = work.get();
    if (rename) {  // both changed the same item
        REQUIRE_FALSE(result.ok());
        CHECK(result.problem().code == "E-LOCKED");
        CHECK(project.session.items().size() == 1);
        CHECK(project.item("biceps").settings["units"] == "cm");
    } else {
        REQUIRE(result.ok());
        CHECK(project.item("biceps mesh").state == "out_of_date");
    }
}

TEST_CASE("long work can be stopped, and leaves nothing behind", "[threads]") {
    add_more_commands();
    ProjectOfTest project;
    project.put({{"name", "biceps"}});
    may_finish = has_begun = false;
    Progress progress;
    std::atomic<int> told{0};
    progress.tell = [&](double share, const std::string&) { told += share == 0.5 ? 1 : 0; };
    auto work = std::async(std::launch::async, [&] {
        return project.session.execute({"LongWork", {{"part", "biceps"}}}, &progress);
    });
    while (told == 0) std::this_thread::sleep_for(1ms);
    progress.stop = true;
    CHECK(work.get().problem().code == "E-DECLINED");
    CHECK(project.session.items().size() == 1);
    CHECK(project.put({{"kind", "mesh"}, {"name", "x"}}) == "mesh-1");  // the number is free again
}

TEST_CASE("a project closed during long work stays as it was", "[threads]") {
    add_more_commands();
    ProjectOfTest project;
    project.put({{"name", "biceps"}});
    const auto before = all_texts(project.folder());
    may_finish = has_begun = false;
    auto work = std::async(std::launch::async,
                           [&] { return project.session.execute({"LongWork", {{"part", "biceps"}}}); });
    while (!has_begun) std::this_thread::sleep_for(1ms);
    project.session.close();
    may_finish = true;
    CHECK(work.get().problem().code == "E-LOCKED");
    CHECK(all_texts(project.folder()) == before);
}

TEST_CASE("changes from many threads come one after the other", "[threads]") {
    add_more_commands();
    ProjectOfTest project;
    std::vector<std::thread> threads;
    std::atomic<int> failed{0};
    std::atomic<bool> stop{false};
    for (int thread = 0; thread < 4; ++thread) {
        threads.emplace_back([&, thread] {
            for (int i = 0; i < 10; ++i) {
                const auto name = std::to_string(thread) + "-" + std::to_string(i);
                if (!project.session.execute({"PutItem", {{"fields", {{"name", name}}}}})) ++failed;
            }
        });
    }
    std::thread reader([&] {
        while (!stop) {
            for (const auto& item : project.session.items()) {
                if (item.id.empty()) ++failed;
            }
            static_cast<void>(project.session.history());
        }
    });
    for (auto& thread : threads) thread.join();
    stop = true;
    reader.join();
    CHECK(failed == 0);
    CHECK(project.session.items().size() == 40);
    CHECK(project.session.history().size() == 41);
    CHECK(project.session.find("part-40").ok());
}

TEST_CASE("a command within a command is one action", "[threads]") {
    add_more_commands();
    ProjectOfTest project;
    project.put({{"name", "biceps"}});
    const auto lines = project.session.history().size();
    CHECK(project.refused("Together", {{"part", "biceps"}, {"fail", true}}).code == "E-TOOL");
    CHECK(project.item("biceps").tags.empty());
    project.run("Together", {{"part", "biceps"}});
    CHECK(project.item("biceps").tags == std::vector<std::string>{"one"});
    CHECK(project.session.history().size() == lines + 1);
    project.run("Undo");
    CHECK(project.item("biceps").tags.empty());
    // A command that says it changes nothing cannot.
    static_cast<void>(project.session.execute({"OnlyLooks", {{"part", "biceps"}}}));
    CHECK_FALSE(project.item("biceps").suppressed);
}
