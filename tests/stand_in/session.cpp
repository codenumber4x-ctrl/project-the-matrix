// Stands in for core/commands/session.cpp until that file exists, see core/CMakeLists.txt. It keeps
// everything in memory. Delete it when the real one is there.
#include "core/commands/session.hpp"

#include <algorithm>
#include <mutex>

namespace matrix {
namespace {

std::vector<CommandInfo> infos;
std::vector<Handler> handlers;

}  // namespace

void add_command(CommandInfo info, Handler handler) {
    infos.push_back(std::move(info));
    handlers.push_back(std::move(handler));
}
const std::vector<CommandInfo>& list_commands() { return infos; }
const CommandInfo* find_command(const std::string& name) {
    const auto found = std::ranges::find(infos, name, &CommandInfo::name);
    return found == infos.end() ? nullptr : &*found;
}

struct Session::State {
    std::mutex lock;
    std::filesystem::path folder;
    std::vector<Item> items;
    std::vector<std::vector<Item>> before;  ///< one list for each action
    std::map<std::string, int> counts;
};

Session::Session(std::string) : state_(std::make_unique<State>()) {}
Session::~Session() = default;

Outcome<Result> Session::execute(const Command& command, Progress* progress) {
    const auto* info = find_command(command.name);
    if (info == nullptr) return Problem{"E-NOTFOUND", "There is no command " + command.name, ""};
    for (const auto& input : info->inputs) {
        if (input.required && !command.inputs.contains(input.name)) {
            return Problem{"E-INPUT", input.name + " is missing", "Give it"};
        }
    }
    const auto saved = items();
    Progress own;
    auto result = handlers[static_cast<std::size_t>(info - infos.data())](
        *this, command.inputs, progress != nullptr ? *progress : own);
    if (!result) {
        state_->items = saved;
    } else if (info->changes_project) {
        state_->before.push_back(saved);
    }
    return result;
}
Outcome<Result> Session::undo(int) {
    state_->items = state_->before.back();
    state_->before.pop_back();
    return Result{};
}
Outcome<Result> Session::open(const std::filesystem::path& folder) {
    state_->folder = folder;
    return Result{};
}
bool Session::is_open() const { return !state_->folder.empty(); }
std::filesystem::path Session::folder() const { return state_->folder; }
std::vector<Item> Session::items() const {
    const std::lock_guard one_at_a_time(state_->lock);
    return state_->items;
}
Outcome<Item> Session::find(const std::string& id_or_name) const {
    std::vector<Item> found;
    for (const auto& item : items()) {
        if (item.id == id_or_name) return item;
        if (item.name == id_or_name) found.push_back(item);
    }
    if (found.size() == 1) return found.front();
    return Problem{"E-NOTFOUND", "There is no single item " + id_or_name, "Choose from the list"};
}
std::string Session::new_id(const std::string& kind) {
    const std::lock_guard one_at_a_time(state_->lock);
    return kind + "-" + std::to_string(++state_->counts[kind]);
}
Outcome<Result> Session::put(const Item& item) {
    const std::lock_guard one_at_a_time(state_->lock);
    const auto old = std::ranges::find(state_->items, item.id, &Item::id);
    old == state_->items.end() ? state_->items.push_back(item) : static_cast<void>(*old = item);
    return Result{};
}

}  // namespace matrix
