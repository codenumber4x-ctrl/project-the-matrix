#include <algorithm>
#include <atomic>
#include <map>
#include <stdexcept>

#include "core/commands/handlers.hpp"
#include "core/commands/session.hpp"

namespace matrix {
namespace {

struct Registry {
    std::vector<CommandInfo> infos;
    std::map<std::string, Handler> handlers;
};

Registry& registry() {
    static Registry all;
    return all;
}

std::atomic<Session*> shared{nullptr};

}  // namespace

void add_command(CommandInfo info, Handler handler) {
    const auto [place, is_new] = registry().handlers.emplace(info.name, std::move(handler));
    if (!is_new) throw std::logic_error("The command " + info.name + " exists already");
    registry().infos.push_back(std::move(info));
}

const std::vector<CommandInfo>& list_commands() { return registry().infos; }

const CommandInfo* find_command(const std::string& name) {
    const auto& infos = registry().infos;
    const auto found = std::ranges::find(infos, name, &CommandInfo::name);
    return found == infos.end() ? nullptr : &*found;
}

const Handler& handler_of(const std::string& name) { return registry().handlers.at(name); }

void share_session(Session* session) { shared = session; }
Session* shared_session() { return shared; }

}  // namespace matrix
