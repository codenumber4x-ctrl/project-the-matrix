// A session in memory, only for work on the window until core has the real one. It writes no files.
#include <algorithm>
#include <ctime>
#include <fstream>
#include <mutex>

#include "core/commands/session.hpp"

namespace matrix {

namespace {


std::vector<CommandInfo>& infos() {
    static std::vector<CommandInfo> all;
    return all;
}

std::vector<Handler>& handlers() {
    static std::vector<Handler> all;
    return all;
}

Session* shared = nullptr;

std::string now() {
    const std::time_t time = std::time(nullptr);
    char text[32];
    std::strftime(text, sizeof text, "%Y-%m-%dT%H:%M:%SZ", std::gmtime(&time));
    return text;
}

Item as_item(const Json& from) {
    Item item;
    item.id = from.value("id", "");
    item.kind = from.value("kind", "part");
    item.name = from.value("name", item.id);
    item.parent = from.value("parent", "");
    item.file = from.value("file", "");
    item.state = from.value("state", "ok");
    item.note = from.value("note", "");
    if (from.contains("tags")) item.tags = from["tags"].get<std::vector<std::string>>();
    if (from.contains("settings")) item.settings = from["settings"];
    return item;
}

}  // namespace

void add_command(CommandInfo info, Handler handler) {
    infos().push_back(std::move(info));
    handlers().push_back(std::move(handler));
}

const std::vector<CommandInfo>& list_commands() { return infos(); }

const CommandInfo* find_command(const std::string& name) {
    const auto found = std::find_if(infos().begin(), infos().end(), [&](const auto& info) { return info.name == name; });
    return found == infos().end() ? nullptr : &*found;
}

struct Session::State {
    struct Moment {
        std::vector<Item> before, after;
        HistoryLine line;
    };

    mutable std::recursive_mutex guard;
    std::string source;
    bool open = false;
    std::filesystem::path folder;
    Json settings;
    std::vector<Item> items;
    std::vector<Problem> problems;
    std::vector<Moment> moments;
    std::map<int, std::function<void(const ChangeEvent&)>> listeners;
    std::map<std::string, int> counts;
    std::vector<std::string> touched;
    int tokens = 0;

    void tell(const ChangeEvent& event) const {
        auto copy = listeners;
        for (const auto& [token, listener] : copy) listener(event);
    }
};

Session::Session(std::string source) : state_(std::make_unique<State>()) { state_->source = std::move(source); }
Session::~Session() = default;

Outcome<Result> Session::execute(const Command& command, Progress* progress) {
    const auto* info = find_command(command.name);
    if (!info) return Problem{"E-NOTFOUND", "There is no command " + command.name, "See: matrix --help"};
    if (info->needs_project && !state_->open) return Problem{"E-NOTFOUND", "No project is open", "Open one first"};
    for (const auto& input : info->inputs) {
        if (input.required && !command.inputs.contains(input.name)) {
            return Problem{"E-INPUT", command.name + " needs " + input.name, "Give a value for it"};
        }
    }
    Progress quiet;
    std::vector<Item> before;
    {
        const std::lock_guard lock(state_->guard);
        before = state_->items;
        state_->touched.clear();
    }
    const auto number = static_cast<std::size_t>(info - infos().data());
    auto outcome = handlers()[number](*this, command.inputs, progress ? *progress : quiet);
    if (!outcome || !info->changes_project) return outcome;
    ChangeEvent event{command.name, {}};
    {
        const std::lock_guard lock(state_->guard);
        std::erase_if(state_->moments, [](const auto& moment) { return moment.line.undone; });
        HistoryLine line{static_cast<long>(state_->moments.size()) + 1, now(), state_->source, command, {}, false};
        state_->moments.push_back({std::move(before), state_->items, std::move(line)});
        event.items = state_->touched;
    }
    state_->tell(event);
    return outcome;
}

Outcome<Result> Session::undo(int steps) {
    {
        const std::lock_guard lock(state_->guard);
        if (!can_undo()) return Problem{"E-NOTFOUND", "There is nothing to undo", "Go on working"};
        for (auto one = state_->moments.rbegin(); one != state_->moments.rend() && steps > 0; ++one) {
            if (one->line.undone) continue;
            one->line.undone = true;
            state_->items = one->before;
            --steps;
        }
    }
    state_->tell({"undo", {}});
    return Result{};
}

Outcome<Result> Session::redo(int steps) {
    {
        const std::lock_guard lock(state_->guard);
        if (!can_redo()) return Problem{"E-NOTFOUND", "There is nothing to redo", "Go on working"};
        for (auto& one : state_->moments) {
            if (!one.line.undone || steps == 0) continue;
            one.line.undone = false;
            state_->items = one.after;
            --steps;
        }
    }
    state_->tell({"redo", {}});
    return Result{};
}

Outcome<Result> Session::open(const std::filesystem::path& folder) {
    std::ifstream file(folder / "stand_in.json");
    if (!file) return Problem{"E-NOTFOUND", folder.string() + " is not a project", "Choose the folder of a project"};
    const Json all = Json::parse(file);
    {
        const std::lock_guard lock(state_->guard);
        state_->folder = folder;
        state_->settings = all.value("settings", Json::object());
        state_->items.clear();
        state_->moments.clear();
        for (const auto& one : all["items"]) state_->items.push_back(as_item(one));
        state_->open = true;
    }
    state_->tell({"open", {}});
    return Result{};
}

void Session::close() {
    state_->open = false;
    state_->items.clear();
    state_->tell({"close", {}});
}

bool Session::is_open() const { return state_->open; }
std::filesystem::path Session::folder() const { return state_->folder; }
Json Session::settings() const { return state_->settings; }

std::vector<Item> Session::items() const {
    const std::lock_guard lock(state_->guard);
    return state_->items;
}

Outcome<Item> Session::find(const std::string& id_or_name) const {
    const std::lock_guard lock(state_->guard);
    for (const auto& item : state_->items) {
        if (item.id == id_or_name || item.name == id_or_name) return item;
    }
    return Problem{"E-NOTFOUND", "There is no " + id_or_name, "Look at the outline"};
}

std::vector<Problem> Session::problems() const { return state_->problems; }

std::vector<HistoryLine> Session::history() const {
    const std::lock_guard lock(state_->guard);
    std::vector<HistoryLine> lines;
    for (const auto& moment : state_->moments) lines.push_back(moment.line);
    return lines;
}

bool Session::can_undo() const {
    const std::lock_guard lock(state_->guard);
    return std::any_of(state_->moments.begin(), state_->moments.end(), [](const auto& one) { return !one.line.undone; });
}

bool Session::can_redo() const {
    const std::lock_guard lock(state_->guard);
    return std::any_of(state_->moments.begin(), state_->moments.end(), [](const auto& one) { return one.line.undone; });
}

int Session::subscribe(std::function<void(const ChangeEvent&)> listener) {
    const std::lock_guard lock(state_->guard);
    state_->listeners[++state_->tokens] = std::move(listener);
    return state_->tokens;
}

void Session::unsubscribe(int token) {
    const std::lock_guard lock(state_->guard);
    state_->listeners.erase(token);
}

std::string Session::new_id(const std::string& kind) {
    const std::lock_guard lock(state_->guard);
    std::string id;
    do {
        id = kind + "-" + std::to_string(++state_->counts[kind]);
    } while (find(id).ok());
    return id;
}

Outcome<Result> Session::put(const Item& item) {
    const std::lock_guard lock(state_->guard);
    state_->touched.push_back(item.id);
    for (auto& known : state_->items) {
        if (known.id == item.id) {
            known = item;
            return Result{};
        }
    }
    state_->items.push_back(item);
    return Result{};
}

Outcome<Result> Session::remove(const std::string& id) {
    const std::lock_guard lock(state_->guard);
    state_->touched.push_back(id);
    std::erase_if(state_->items, [&](const Item& item) { return item.id == id; });
    return Result{};
}

Outcome<Result> Session::write_text(const std::string&, const std::string&) { return Result{}; }

void share_session(Session* session) { shared = session; }
Session* shared_session() { return shared; }

}  // namespace matrix
