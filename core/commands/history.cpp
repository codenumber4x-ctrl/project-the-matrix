#include "core/commands/history.hpp"

#include <algorithm>
#include <chrono>
#include <format>

namespace matrix {
namespace {

Json to_json(const Changes& changes) {
    Json all = Json::object();
    for (const auto& [name, change] : changes) {
        if (!change.existed || !change.exists) {
            all[name] = change.exists ? Json{{"new", change.hunks[0].after}}
                                      : Json{{"deleted", change.hunks[0].before}};
            continue;
        }
        Json hunks = Json::array();
        for (const auto& hunk : change.hunks) {
            hunks.push_back({{"line", hunk.line + 1}, {"before", hunk.before}, {"after", hunk.after}});
        }
        all[name] = hunks;
    }
    return all;
}

Changes changes_from(const Json& all) {
    Changes changes;
    for (const auto& [name, change] : all.items()) {
        if (change.is_object()) {
            const bool is_new = change.contains("new");
            changes[name] = {!is_new, is_new, {{0, change.value("deleted", ""), change.value("new", "")}}};
            continue;
        }
        FileChange lines;
        for (const auto& hunk : change) {
            lines.hunks.push_back(
                {hunk.at("line").get<std::size_t>() - 1, hunk.at("before"), hunk.at("after")});
        }
        changes[name] = lines;
    }
    return changes;
}

std::string to_line(const Json& json) {
    return json.dump(-1, ' ', false, Json::error_handler_t::replace) + "\n";
}

/// Text as a piece of a Python script. The marks of JSON for text are the same in Python.
std::string python(const Json& value) {
    if (value.is_null()) return "None";
    if (value.is_boolean()) return value.get<bool>() ? "True" : "False";
    if (!value.is_structured()) return value.dump();
    std::string text = value.is_object() ? "{" : "[";
    for (const auto& [name, entry] : value.items()) {
        if (text.size() > 1) text += ", ";
        if (value.is_object()) text += Json(name).dump() + ": ";
        text += python(entry);
    }
    return text + (value.is_object() ? "}" : "]");
}

}  // namespace

std::string time_now() {
    return std::format("{:%FT%TZ}",
                       std::chrono::floor<std::chrono::seconds>(std::chrono::system_clock::now()));
}

Outcome<History> History::read(const std::string& text) {
    History history;
    std::size_t number = 0;
    while (history.length_ < text.size()) {
        const auto end = text.find('\n', history.length_);
        if (end == std::string::npos) break;  // cut off by a crash
        ++number;
        try {
            const Json line = Json::parse(text.substr(history.length_, end - history.length_));
            Event event;
            event.after = line.value("sha256", std::map<std::string, std::string>{});
            event.saved = line.value("saved", true);
            if (line.contains("undo") || line.contains("redo")) {
                event.kind = line.contains("undo") ? Event::undo : Event::redo;
                event.numbers = line.at(event.kind == Event::undo ? "undo" : "redo").get<std::vector<long>>();
            } else if (line.contains("save")) {
                event.kind = Event::save;
            } else {
                Act act{.number = line.at("number"),
                        .time = line.at("time"),
                        .source = line.at("source"),
                        .command = {line.at("command"), line.at("inputs")},
                        .changes = changes_from(line.at("change")),
                        .returns_to = line.value("returns_to", std::size_t{0})};
                if (act.number != history.next_number()) throw std::out_of_range("a line is missing");
                event.numbers = {act.number};
                history.acts_.push_back(std::move(act));
            }
            for (const long n : event.numbers) {
                if (n < 1 || n >= history.next_number()) throw std::out_of_range("no such action");
            }
            history.follow(event);
        } catch (const std::exception&) {
            return Problem{"E-READ", std::format("{}, line {} is damaged", kHistoryFile, number),
                           "The project itself is not affected"};
        }
        history.length_ = end + 1;
    }
    return history;
}

void History::follow(const Event& event) {
    for (const long number : event.numbers) {
        auto& from = event.kind == Event::undo ? done_ : undone_;
        auto& to = event.kind == Event::undo ? undone_ : done_;
        if (event.kind == Event::act) {
            undone_.clear();
            done_.push_back(number);
        } else {
            if (from.empty() || from.back() != number) throw std::out_of_range("not the last action");
            from.pop_back();
            to.push_back(number);
        }
    }
    events_.push_back(event);
}

std::string History::add(Event event, Json line) {
    if (!event.after.empty()) line["sha256"] = event.after;
    if (!event.saved) line["saved"] = false;
    follow(event);
    auto text = to_line(line);
    length_ += text.size();
    return text;
}

std::string History::add_act(Act act, const std::map<std::string, std::string>& after, bool saved) {
    act.number = next_number();
    act.time = time_now();
    Json line = {{"number", act.number},         {"time", act.time},
                 {"source", act.source},         {"command", act.command.name},
                 {"inputs", act.command.inputs}, {"change", to_json(act.changes)}};
    if (act.returns_to > 0) line["returns_to"] = act.returns_to;
    acts_.push_back(std::move(act));
    return add({Event::act, {acts_.back().number}, after, saved}, std::move(line));
}

std::string History::add_undo(int steps, const std::map<std::string, std::string>& after, bool saved) {
    const std::vector<long> numbers(done_.rbegin(), done_.rbegin() + steps);
    return add({Event::undo, numbers, after, saved}, {{"undo", numbers}, {"time", time_now()}});
}

std::string History::add_redo(int steps, const std::map<std::string, std::string>& after, bool saved) {
    const std::vector<long> numbers(undone_.rbegin(), undone_.rbegin() + steps);
    return add({Event::redo, numbers, after, saved}, {{"redo", numbers}, {"time", time_now()}});
}

std::string History::add_save() {
    return add({Event::save, {}, {}, true}, {{"save", true}, {"time", time_now()}});
}

std::vector<long> History::undoable() const {
    return done_.empty() ? done_ : std::vector<long>(done_.begin() + 1, done_.end());
}

Outcome<files::Written> History::move(project::Texts& texts, std::size_t from, std::size_t to,
                                      const std::string& only) const {
    const bool back = to < from;
    while (from != to) {
        const Event& event = events_[back ? from - 1 : from];
        for (std::size_t i = 0; i < event.numbers.size(); ++i) {
            // Undoing an undo means doing it again, in the other order.
            const long number = event.numbers[back ? event.numbers.size() - 1 - i : i];
            const bool reverse = (event.kind == Event::undo) != back;
            const auto& changes = acts_[static_cast<std::size_t>(number - 1)].changes;
            const auto one = changes.find(only);
            if (!only.empty() && one == changes.end()) continue;
            auto done = apply(only.empty() ? changes : Changes{*one}, reverse, texts);
            if (!done) return done.problem();
        }
        back ? --from : ++from;
    }
    return files::Written{};
}

std::map<std::string, std::string> History::files_after(std::size_t events) const {
    std::map<std::string, std::string> files;
    for (std::size_t i = 0; i < events; ++i) {
        for (const auto& [name, fingerprint] : events_[i].after) files[name] = fingerprint;
    }
    std::erase_if(files, [](const auto& file) { return file.second.empty(); });
    return files;
}

std::optional<std::size_t> History::moment_of(const std::string& name, const std::string& fingerprint,
                                              std::size_t from) const {
    const auto files = files_after(from);
    const auto place = files.find(name);
    std::string present = place == files.end() ? "" : place->second;
    std::optional<std::size_t> found;
    for (std::size_t i = from; i <= events_.size(); ++i) {
        if (present == fingerprint) found = i;
        if (i == events_.size()) break;
        const auto& after = events_[i].after;
        if (const auto changed = after.find(name); changed != after.end()) present = changed->second;
    }
    return found;
}

std::size_t History::surely_saved(bool crashed) const {
    std::size_t count = events_.size();
    if (crashed && count > 1 && events_.back().kind != Event::save) --count;
    while (count > 1 && !events_[count - 1].saved) --count;
    return count;
}

std::size_t History::last_save() const {
    const auto found = std::ranges::find(events_.rbegin(), events_.rend(), Event::save, &Event::kind);
    return static_cast<std::size_t>(events_.rend() - found);
}

std::vector<HistoryLine> History::lines() const {
    std::vector<HistoryLine> lines;
    for (const auto& act : acts_) {
        ChangeSet change;
        for (const auto& [name, file] : act.changes) {
            std::string before, after;
            for (const auto& hunk : file.hunks) before += hunk.before, after += hunk.after;
            if (file.existed) change.before[name] = before;
            if (file.exists) change.after[name] = after;
        }
        lines.push_back({act.number, act.time, act.source, act.command, std::move(change), true});
    }
    for (const long number : done_) lines[static_cast<std::size_t>(number - 1)].undone = false;
    return lines;
}

/// The acts that made the project what it was after so many events. A return to a saved state leaves out all
/// that it took back.
std::vector<long> History::kept_after(std::size_t events) const {
    std::vector<long> done, undone;
    for (std::size_t i = 0; i < events; ++i) {
        for (const long number : events_[i].numbers) {
            if (events_[i].kind == Event::undo) {
                done.pop_back();
            } else {
                done.push_back(number);
            }
        }
    }
    std::vector<long> kept;
    for (const long number : done) {
        const auto& act = acts_[static_cast<std::size_t>(number - 1)];
        if (act.returns_to > 0) {
            kept = kept_after(act.returns_to);
        } else {
            kept.push_back(number);
        }
    }
    return kept;
}

std::string History::as_python(long first, long last) const {
    std::string script =
        "# Makes the same project again. Give the new folder: python script.py arm-again.matrix\n"
        "import sys\n\nfrom matrix._core import Session\n\nsession = Session(\"python\")\n";
    const auto call = [&](const std::string& name, const std::string& inputs) {
        script += std::format("session.execute({}, {})\n", python(name), inputs);
    };
    for (const long number : kept_after(events_.size())) {
        const auto& act = acts_[static_cast<std::size_t>(number - 1)];
        const bool makes_project = number == 1;
        if (number < first || number > last) continue;
        if (!makes_project) {
            call(act.command.name, python(act.command.inputs));
            continue;
        }
        Json inputs = act.command.inputs;
        inputs.erase("path");
        call("NewProject",
             "{\"path\": sys.argv[1]" + (inputs.empty() ? "}" : ", " + python(inputs).substr(1)));
        if (act.command.name == "NewProject") continue;
        // The history began later than the project, so the project is written as it was then.
        for (const auto& [name, change] : act.changes) {
            call("SetValue", python(Json{{"item", name}, {"value", change.hunks[0].after}}));
        }
    }
    return script;
}

}  // namespace matrix
