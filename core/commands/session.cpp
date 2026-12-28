// LOCAL STAND-IN, never committed
#include "core/commands/session.hpp"
#include "core/files/atomic_write.hpp"
namespace matrix {
struct Session::State { std::filesystem::path folder; };
static std::vector<std::pair<CommandInfo, Handler>>& all() { static std::vector<std::pair<CommandInfo, Handler>> a; return a; }
static std::vector<CommandInfo>& infos() { static std::vector<CommandInfo> a; return a; }
void add_command(CommandInfo i, Handler h) { infos().push_back(i); all().emplace_back(i, h); }
const std::vector<CommandInfo>& list_commands() { return infos(); }
const CommandInfo* find_command(const std::string& n) { for (auto& i : infos()) if (i.name == n) return &i; return nullptr; }
Session::Session(std::string) : state_(std::make_unique<State>()) {}
Session::~Session() = default;
Outcome<Result> Session::execute(const Command& c, Progress* p) {
    Progress none;
    for (auto& [i, h] : all()) if (i.name == c.name) return h(*this, c.inputs, p ? *p : none);
    return Problem{"E-NOTFOUND", "no command " + c.name, ""};
}
Outcome<Result> Session::undo(int) { return Result{}; }
Outcome<Result> Session::redo(int) { return Result{}; }
Outcome<Result> Session::open(const std::filesystem::path& f) { state_->folder = f; return Result{}; }
void Session::close() { state_->folder.clear(); }
bool Session::is_open() const { return !state_->folder.empty(); }
std::filesystem::path Session::folder() const { return state_->folder; }
Json Session::settings() const { return {}; }
std::vector<Item> Session::items() const { return {}; }
Outcome<Item> Session::find(const std::string&) const { return Problem{"E-NOTFOUND", "", ""}; }
std::vector<Problem> Session::problems() const { return {}; }
std::vector<HistoryLine> Session::history() const { return {}; }
bool Session::can_undo() const { return false; }
bool Session::can_redo() const { return false; }
int Session::subscribe(std::function<void(const ChangeEvent&)>) { return 0; }
void Session::unsubscribe(int) {}
std::string Session::new_id(const std::string& k) { return k + "-1"; }
Outcome<Result> Session::put(const Item&) { return Result{}; }
Outcome<Result> Session::remove(const std::string&) { return Result{}; }
Outcome<Result> Session::write_text(const std::string& f, const std::string& t) {
    if (t.empty()) { std::filesystem::remove(state_->folder / f); return Result{}; }
    const auto w = files::write_safely(state_->folder / f, t); if (!w) return w.problem(); return Result{};
}
static Session* shared = nullptr;
void share_session(Session* s) { shared = s; }
Session* shared_session() { return shared; }
}
