#include "core/project/project_io.hpp"

#include <algorithm>
#include <chrono>
#include <format>

#include "core/files/fingerprint.hpp"
#include "core/settings/settings.hpp"

namespace matrix::project {
namespace {

namespace fs = std::filesystem;

constexpr std::size_t kMostRecent = 20;
constexpr const char* kIgnored = "# Large files that can be made again\ncache/\nruns/\n.lock\n";

fs::path recent_file() { return settings::state_folder() / "recent.yaml"; }

Problem disk_problem(const fs::path& path, const std::error_code& reason) {
    return {"E-DISK", std::format("{} could not be written: {}", path.string(), reason.message()),
            "Free space, or choose another folder"};
}

Outcome<files::Written> put(const fs::path& folder, const std::string& name, const std::string* text) {
    const fs::path path = folder / name;
    std::error_code failed;
    if (text == nullptr) {
        fs::remove(path, failed);
        if (failed) return disk_problem(path, failed);
        return files::Written{};
    }
    fs::create_directories(path.parent_path(), failed);
    if (failed) return disk_problem(path, failed);
    return files::write_safely(path, *text);
}

const std::string* text_in(const Texts& texts, const std::string& name) {
    const auto found = texts.find(name);
    return found == texts.end() ? nullptr : &found->second;
}

}  // namespace

bool is_utf8(const std::string& text) {
    try {
        static_cast<void>(Json(text).dump());
        return true;
    } catch (const Json::exception&) {
        return false;
    }
}

fs::path place_of(const fs::path& folder, const std::string& file) {
    return (folder / file).lexically_normal();
}

namespace {

std::set<std::string> names_in(const fs::path& folder) {
    std::set<std::string> names{kProjectFile};
    for (const char* below : {"studies", "materials", "devices", "regions", "cameras"}) {
        std::error_code failed;
        for (const auto& entry : fs::directory_iterator(folder / below, failed)) {
            const auto name = entry.path().filename().string();
            const bool is_yaml = entry.path().extension() == ".yaml" && !name.starts_with('.');
            if (is_yaml && entry.is_regular_file(failed)) names.insert(std::string(below) + "/" + name);
        }
    }
    return names;
}

}  // namespace

Outcome<Texts> read_texts(const fs::path& folder, const std::set<std::string>& more) {
    std::set<std::string> names = names_in(folder);
    names.insert(more.begin(), more.end());
    Texts texts;
    for (const auto& name : names) {
        if (!fs::exists(folder / name)) continue;
        auto text = files::read_all(folder / name);
        if (!text) return text.problem();
        if (!is_utf8(text.value())) {
            return Problem{"E-FORMAT", name + " is not a text file in UTF-8",
                           "Save it as UTF-8 in a text editor"};
        }
        texts.emplace(name, std::move(text.value()));
    }
    return texts;
}

Stamps stamps_of(const fs::path& folder, const Texts& known) {
    Stamps stamps;
    const auto add = [&](const std::string& name) {
        std::error_code failed;
        const auto time = fs::last_write_time(folder / name, failed);
        if (failed) return;
        const auto size = fs::file_size(folder / name, failed);
        stamps[name] = {time, failed ? 0 : size};
    };
    for (const auto& name : names_in(folder)) add(name);
    for (const auto& [name, text] : known) add(name);
    return stamps;
}

Outcome<files::Written> write_texts(const fs::path& folder, const Texts& before, const Texts& after) {
    std::set<std::string> names;
    for (const auto& [name, text] : before) names.insert(name);
    for (const auto& [name, text] : after) names.insert(name);
    std::vector<std::string> written;
    for (const auto& name : names) {
        const auto *old = text_in(before, name), *now = text_in(after, name);
        if (old != nullptr && now != nullptr && *old == *now) continue;
        const auto done = put(folder, name, now);
        if (done) {
            written.push_back(name);
            continue;
        }
        for (const auto& earlier : written)
            static_cast<void>(put(folder, earlier, text_in(before, earlier)).ok());
        return done;
    }
    return files::Written{};
}

Outcome<Texts> first_texts(const std::string& name) {
    const Json show = settings::value_of("units.show");
    const Json fields = {{"format", kFormat},
                         {"name", name},
                         {"units", {{"show", show}}},
                         {"solver", settings::value_of("solver.tissue")}};
    return Texts{{kProjectFile, yaml::write(fields)}};
}

Outcome<files::Written> make_folder(const fs::path& folder) {
    std::error_code failed;
    fs::create_directories(folder, failed);
    if (failed) return disk_problem(folder, failed);
    return files::write_safely(folder / ".gitignore", kIgnored);
}

Outcome<files::Written> copy_project(const fs::path& from, const fs::path& to) {
    try {
        fs::create_directories(to);
        for (const auto& entry : fs::directory_iterator(from)) {
            const auto name = entry.path().filename().string();
            if (name == "cache" || name == "runs" || name == "history.jsonl" || name == ".lock" ||
                name == ".git") {
                continue;
            }
            fs::copy(entry.path(), to / name, fs::copy_options::recursive);
        }
    } catch (const fs::filesystem_error& error) {
        return disk_problem(to, error.code());
    }
    return files::Written{};
}

std::map<std::string, State> find_states(const fs::path& folder, const Model& model) {
    std::map<std::string, State> states;
    for (const auto& entry : model.entries()) {
        const Item& item = entry->item;
        if (item.file.empty()) continue;
        if (const std::string* text = model.text(item.file)) {
            const auto content = yaml::read(*text, item.file);
            if (!content) states[item.id] = {"failed", content.problem().text};
            continue;
        }
        std::error_code failed;
        const auto place = place_of(folder, item.file);
        if (fs::exists(place, failed)) {
            if (!item.settings.contains("link") || entry->sha256.empty()) continue;
            const auto now = files::fingerprint(place);
            if (now && now.value() != entry->sha256) {
                states[item.id] = {"out_of_date",
                                   item.file + " was changed in the other project. Refresh this item"};
            }
            continue;
        }
        if (item.file.starts_with("cache/")) {
            states[item.id] = {"out_of_date", item.file + " is gone. It can be made again"};
        } else {
            states[item.id] = {"missing", item.file + " is gone"};
        }
    }
    return states;
}

std::vector<fs::path> recent_projects() {
    std::vector<fs::path> projects;
    const auto text = files::read_all(recent_file());
    const auto list = text ? yaml::read(text.value(), "recent.yaml") : Outcome<Json>(Json());
    if (!list) return projects;
    for_each_text(list.value(), [&](const std::string& path) {
        std::error_code failed;
        if (fs::exists(fs::path(path) / kProjectFile, failed)) projects.emplace_back(path);
    });
    return projects;
}

void remember_project(const fs::path& folder) {
    Json list = Json::array({folder.string()});
    for (const auto& other : recent_projects()) {
        if (other != folder && list.size() < kMostRecent) list.push_back(other.string());
    }
    std::error_code ignored;  // a list for comfort. The project opens without it
    fs::create_directories(recent_file().parent_path(), ignored);
    static_cast<void>(files::write_safely(recent_file(), yaml::write(list)).ok());
}

std::vector<Autosave> list_autosaves(const fs::path& folder) {
    std::vector<Autosave> saves;
    std::error_code failed;
    for (const auto& entry : fs::directory_iterator(folder / "cache" / "autosaves", failed)) {
        if (fs::exists(entry.path() / kProjectFile, failed)) {
            saves.push_back({entry.path().filename().string(), entry.path()});
        }
    }
    std::ranges::sort(saves, std::greater{}, &Autosave::time);
    return saves;
}

void autosave(const fs::path& folder, const Texts& texts) {
    const auto name = [](std::chrono::system_clock::time_point time) {
        return std::format("{:%Y%m%dT%H%M%SZ}", std::chrono::floor<std::chrono::seconds>(time));
    };
    const auto now = std::chrono::system_clock::now();
    const auto minutes = settings::value_of("saving.copy_every").get<double>();
    const auto wait = std::chrono::seconds(static_cast<long>(60 * minutes));
    const auto saves = list_autosaves(folder);
    if (!saves.empty() && saves.front().time > name(now - wait)) return;
    // The name appears only when the copy is whole.
    const fs::path place = folder / "cache" / "autosaves", unfinished = place / ".unfinished";
    std::error_code failed;
    fs::remove_all(unfinished, failed);
    if (!write_texts(unfinished, {}, texts)) return;
    fs::rename(unfinished, place / name(now), failed);
    const auto days =
        std::chrono::hours(24 * static_cast<long>(settings::value_of("saving.keep_copies").get<double>()));
    for (const auto& save : saves) {
        if (save.time < name(now - days)) fs::remove_all(save.folder, failed);
    }
}

}  // namespace matrix::project
