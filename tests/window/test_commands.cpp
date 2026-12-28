#include <chrono>
#include <thread>

#include "apps/desktop/pages/pages.hpp"
#include "tests/window/helpers.hpp"

namespace matrix::tests {

namespace {

CommandInfo about(const std::string& name, const std::string& group, bool changes, bool is_long) {
    CommandInfo info;
    info.name = name;
    info.group = group;
    info.label = name;
    info.help = "Only for tests.";
    info.inputs = {InputInfo{"answer", "text", "How it ends.", false, nullptr, {}}};
    info.changes_project = changes;
    info.is_long = is_long;
    return info;
}

Outcome<Result> end_as_told(Session&, const Json& inputs, Progress&) {
    const auto answer = inputs.value("answer", "");
    if (answer == "missing") return Problem{"E-MISSING", "TestTool is not installed", "Install TestTool"};
    if (answer == "wrong") return Problem{"E-INPUT", "The value is wrong", "Give another value"};
    return Result{};
}

/// Runs until it is told to stop, but never longer than 20 seconds.
Outcome<Result> wait_for_stop(Session&, const Json&, Progress& progress) {
    for (int i = 0; i < 2000 && !progress.stop; ++i) {
        if (progress.tell) progress.tell(0.25, "Waiting");
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    return Problem{"E-STOPPED", "Stopped", "Start it again"};
}

Outcome<Result> add_item(Session& session, const Json& inputs, Progress&) {
    Item item;
    item.kind = inputs["kind"];
    item.id = session.new_id(item.kind);
    item.name = inputs["name"];
    item.file = inputs.value("file", "");
    item.state = inputs.value("state", "ok");
    item.note = inputs.value("note", "");
    if (inputs.contains("tags")) item.tags = inputs["tags"].get<std::vector<std::string>>();
    if (inputs.contains("settings")) item.settings = inputs["settings"];
    if (inputs.contains("text")) {
        if (const auto written = session.write_text(item.file, inputs["text"]); !written) return written;
    }
    return session.put(item);
}

}  // namespace

void add_test_commands() {
    auto info = about("TestAddItem", "Test", true, false);
    info.inputs.clear();
    for (const char* name : {"kind", "name", "file", "state", "note", "tags", "settings", "text"}) {
        const std::string text = name;
        const bool needed = text == "kind" || text == "name";
        const std::string kind = text == "tags" || text == "settings" ? "table" : "text";
        info.inputs.push_back(InputInfo{text, kind, "For tests.", needed, nullptr, {}});
    }
    add_command(info, add_item);
    for (const auto& page : desktop::all_pages()) {
        const std::string key = page.key.toStdString();
        add_command(about("TestEnd-" + key, page.group, false, false), end_as_told);
        add_command(about("TestWait-" + key, page.group, false, true), wait_for_stop);
    }
}

}  // namespace matrix::tests
