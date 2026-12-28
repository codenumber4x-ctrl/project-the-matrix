#include "adapters/commands/part_files.hpp"

#include <algorithm>
#include <format>
#include <thread>

#include "core/files/fingerprint.hpp"

namespace matrix::commands {

namespace fs = std::filesystem;

Outcome<geometry::Imported> read_item(const fs::path& folder, const Item& item) {
    const auto unit = unit_in(item.settings, "units");
    if (!unit) return unit.problem();
    return geometry::import_file(folder / item.file, {.unit = unit.value()});
}

std::string file_name(const std::string& name) {
    std::string result;
    for (const char c : name) {
        const auto byte = static_cast<unsigned char>(c);
        if (std::isalnum(byte) != 0 || byte > 127) {
            result += static_cast<char>(std::tolower(byte));
        } else if (!result.empty() && result.back() != '-') {
            result += '-';
        }
    }
    while (result.ends_with('-')) result.pop_back();
    return result.empty() ? "part" : result;
}

Outcome<KeptFile> keep(const fs::path& folder, const std::string& name, std::string_view data) {
    std::error_code error;
    fs::create_directories(folder / "geometry", error);
    if (error)
        return Problem{"E-DISK", std::format("geometry/ cannot be made: {}", error.message()),
                       "Check the disk"};
    const auto fingerprint = files::fingerprint_of(data);
    const fs::path wanted(name);
    for (int number = 1;; ++number) {
        const auto stem = file_name(wanted.stem().string()) + (number == 1 ? "" : std::format("-{}", number));
        const auto file = "geometry/" + stem + wanted.extension().string();
        if (fs::exists(folder / file)) {
            const auto there = files::fingerprint(folder / file);
            if (!there || there.value() != fingerprint) continue;
        } else if (const auto written = files::write_safely(folder / file, data); !written) {
            return written.problem();
        }
        return KeptFile{file, fingerprint};
    }
}

Outcome<KeptFile> keep_copy(const fs::path& folder, const fs::path& source) {
    const auto data = files::read_all(source);
    if (!data) return data.problem();
    return keep(folder, source.filename().string(), data.value());
}

namespace {

void set_state(Item& item, const std::vector<Problem>& problems) {
    item.state = problems.empty() ? "ok" : "warning";
    item.note.clear();
    for (const auto& problem : problems) item.note += (item.note.empty() ? "" : ". ") + problem.text;
}

}  // namespace

void describe(Item& part, const geometry::FileCheck& check) {
    const auto facts = facts_of(check);
    for (const auto* name :
         {"format", "points", "triangles", "pieces", "closed", "volume_m3", "area_m2", "low_m", "high_m"}) {
        part.settings[name] = facts.at(name);
    }
    part.settings["faults"] = facts.at("problems");
    set_state(part, check.problems);
}

void describe_mesh(Item& mesh, const Json& facts, const std::vector<Problem>& warnings) {
    for (const auto& [name, value] : facts.items()) mesh.settings[name] = value;
    set_state(mesh, warnings);
}

Outcome<std::vector<Item>> chosen_parts(const Session& session, const Json& inputs, const std::string& name) {
    std::vector<Item> parts;
    const auto names = list_of(inputs, name);
    for (const auto& wanted : names) {
        const auto item = session.find(wanted);
        if (!item) return item.problem();
        if (item.value().kind != "part") {
            return Problem{"E-INPUT", std::format("{} is a {}, not a part", wanted, item.value().kind),
                           "Choose a part"};
        }
        parts.push_back(item.value());
    }
    if (!names.empty()) return parts;
    for (const auto& item : session.items()) {
        if (item.kind == "part" && !item.suppressed) parts.push_back(item);
    }
    if (parts.empty()) return Problem{"E-NOTFOUND", "The project has no parts yet", "Import a shape first"};
    return parts;
}

Outcome<Result> mark_meshes(Session& session, const std::string& part, const std::string& why) {
    for (auto& item : session.items()) {
        if (item.kind != "mesh" || item.parent != part) continue;
        item.state = "out_of_date";
        item.note = why;
        if (const auto put = session.put(item); !put) return put.problem();
    }
    return Result{};
}

void side_by_side(std::size_t jobs, int workers, const std::atomic<bool>& stop,
                  const std::function<void(std::size_t)>& work) {
    std::atomic<std::size_t> next{0};
    std::vector<std::jthread> threads;
    for (int w = 0; w < std::min<int>(workers, static_cast<int>(std::min<std::size_t>(jobs, 64))); ++w) {
        threads.emplace_back([&] {
            for (auto job = next++; job < jobs && !stop; job = next++) work(job);
        });
    }
}

}  // namespace matrix::commands
