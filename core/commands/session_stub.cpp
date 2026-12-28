// LOCAL ONLY, never commit: stands in for part A.
#include <algorithm>
#include <map>
#include <mutex>

#include "core/commands/session.hpp"
#include "core/files/atomic_write.hpp"

namespace fs = std::filesystem;
namespace matrix {
namespace {
std::vector<CommandInfo>& infos() { static std::vector<CommandInfo> list; return list; }
std::map<std::string, Handler>& handlers() { static std::map<std::string, Handler> list; return list; }
}
struct Session::State { fs::path folder; std::vector<Item> items; std::map<std::string, int> counts; };
void add_command(CommandInfo info, Handler handler) { handlers()[info.name] = std::move(handler); infos().push_back(std::move(info)); }
const std::vector<CommandInfo>& list_commands() { return infos(); }
const CommandInfo* find_command(const std::string& name) {
    const auto f = std::ranges::find(infos(), name, &CommandInfo::name);
    return f == infos().end() ? nullptr : &*f;
}
Session::Session(std::string) : state_(std::make_unique<State>()) {}
Session::~Session() = default;
Outcome<Result> Session::execute(const Command& command, Progress* progress) {
    Progress none;
    if (command.name == "NewProject") { state_->folder = command.inputs.at("path").get<std::string>(); fs::create_directories(state_->folder / "studies"); return Result{}; }
    const auto* info = find_command(command.name);
    if (info == nullptr) return Problem{"E-NOTFOUND", "no command", ""};
    if (info->needs_project && !is_open()) return Problem{"E-INPUT", "no project", ""};
    return handlers()[command.name](*this, command.inputs, progress ? *progress : none);
}
bool Session::is_open() const { return !state_->folder.empty(); }
fs::path Session::folder() const { return state_->folder; }
std::vector<Item> Session::items() const { return state_->items; }
Outcome<Item> Session::find(const std::string& name) const {
    for (const auto& i : state_->items) if (i.id == name || i.name == name) return i;
    return Problem{"E-NOTFOUND", "There is no item \"" + name + "\"", "Choose from the list"};
}
std::string Session::new_id(const std::string& kind) { return kind + "-" + std::to_string(++state_->counts[kind]); }
Outcome<Result> Session::put(const Item& item) {
    for (auto& i : state_->items) if (i.id == item.id) { i = item; return Result{}; }
    state_->items.push_back(item); return Result{};
}
Outcome<Result> Session::write_text(const std::string& file, const std::string& text) {
    if (auto w = files::write_safely(state_->folder / file, text); !w) return w.problem();
    return Result{};
}
}
