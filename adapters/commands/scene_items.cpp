#include "adapters/commands/scene_items.hpp"

#include <algorithm>
#include <format>
#include <thread>

#include "adapters/commands/part_files.hpp"
#include "core/validation/study.hpp"

namespace matrix::commands {

namespace fs = std::filesystem;

Outcome<Item> add_text_item(Session& session, const std::string& kind, const std::string& folder,
                            const std::string& name, const std::string& text) {
    if (!validation::is_file_name(name)) {
        return Problem{"E-INPUT", std::format("\"{}\" cannot be the name of a {}", name, kind),
                       "Use letters, digits, - and _, because it is also the name of a file"};
    }
    Item item{
        .id = "", .kind = kind, .name = name, .file = std::format("{}/{}.yaml", folder, name), .state = "ok"};
    if (session.text(item.file) || fs::exists(session.folder() / item.file)) {
        return Problem{"E-INPUT", std::format("There is a {} \"{}\" already", kind, name),
                       "Give another name"};
    }
    item.id = session.new_id(kind);
    if (const auto written = session.write_text(item.file, text); !written) return written.problem();
    if (const auto added = session.put(item); !added) return added.problem();
    return item;
}

Outcome<Item> choose_item(const Session& session, const std::string& kind, const std::string& name) {
    std::vector<Item> all;
    for (auto& item : session.items()) {
        if (item.kind != kind) continue;
        if (item.name == name || item.id == name) return item;
        if (!item.suppressed) all.push_back(std::move(item));
    }
    if (name.empty() && all.size() == 1) return all.front();
    if (!name.empty()) {
        return Problem{"E-NOTFOUND", std::format("There is no {} \"{}\"", kind, name),
                       std::format("Choose one of the project, or make a new {}", kind)};
    }
    if (all.empty())
        return Problem{"E-NOTFOUND", std::format("The project has no {} yet", kind),
                       std::format("Make a new {}", kind)};
    return Problem{"E-INPUT", std::format("The project has {} of this kind: {}", all.size(), kind),
                   "Say which one"};
}

Outcome<Item> new_result(Session& session, const std::string& kind, const Item& parent) {
    Item item{.id = "", .kind = kind, .name = "", .parent = parent.id, .state = "ok"};
    std::error_code failed;
    do {  // one that was undone leaves its folder behind
        item.id = session.new_id(kind);
        item.file = "runs/" + item.id;
    } while (fs::exists(session.folder() / item.file, failed));
    item.name = std::format("{} {}", parent.name, item.id.substr(item.id.find('-') + 1));
    fs::create_directories(session.folder() / item.file, failed);
    if (failed)
        return Problem{"E-DISK", std::format("{} cannot be made: {}", item.file, failed.message()),
                       "Check the disk"};
    return item;
}

Outcome<std::vector<Item>> parts_named(const Session& session, const std::vector<std::string>& names) {
    Json inputs = Json::object();
    if (!names.empty()) inputs["parts"] = names;
    return chosen_parts(session, inputs, "parts");
}

int cores_in(const Json& inputs) {
    const long here = std::max(1U, std::thread::hardware_concurrency());
    return static_cast<int>(std::clamp(inputs.value("cores", here), 1L, here));
}

}  // namespace matrix::commands
