#include <sched.h>
#include <yaml-cpp/depthguard.h>

#include <algorithm>
#include <cstdlib>
#include <format>

#include "core/files/atomic_write.hpp"
#include "core/settings/settings.hpp"
#include "core/validation/block.hpp"

namespace fs = std::filesystem;

namespace matrix::validation {
namespace {

constexpr std::string_view kAnatomy = "$MATRIX_ANATOMY/";
constexpr double kLocking = 0.45;  ///< above this our four-corner elements are clearly too stiff

/// A file, from the folder of the study, or from $MATRIX_ANATOMY. It must exist.
fs::path path_of(Block& block, const std::string& name, const fs::path& folder) {
    const auto text = block.text(name);
    if (text.empty()) return {};
    std::string fix = "Paths start at the folder of the study";
    fs::path path = folder / text;
    if (text.starts_with(kAnatomy)) {
        const auto inside = text.substr(kAnatomy.size());
        path = anatomy_folder() / inside;
        if (inside.starts_with("bodyparts3d/")) fix = "Run: bash packaging/anatomy/fetch_bodyparts3d.sh";
        if (inside.starts_with("z-anatomy/")) fix = "Run: bash packaging/anatomy/fetch_z_anatomy.sh";
    } else if (const char* home = std::getenv("HOME"); home != nullptr && text.starts_with("~/")) {
        path = fs::path(home) / text.substr(2);
    }
    std::error_code ignored;  // a name that is too long, for example
    if (fs::is_regular_file(path, ignored)) return path;
    const auto shown = path.string();
    block.note(name,
               std::format("There is no file {}", shown.size() < 300 ? shown : shown.substr(0, 300) + "..."),
               fix, "E-NOTFOUND");
    return {};
}

}  // namespace

const Item* item_in(Block& block, const std::string& field, const std::string& kind,
                    const Surroundings& project) {
    const auto wanted = block.text(field);
    if (wanted.empty()) return nullptr;
    if (project.folder.empty()) {
        block.note(field, "Items belong to a project, and none is open",
                   "Open the project, or name a file here");
        return nullptr;
    }
    const Item* found = nullptr;
    std::string known;
    for (const auto& item : project.items) {
        if (item.kind != kind) continue;
        if (item.id == wanted) return &item;
        known += (known.empty() ? "" : ", ") + item.name;
        if (item.name != wanted) continue;
        if (found != nullptr) {
            block.note(field, std::format("More than one {} is called \"{}\"", kind, wanted),
                       std::format("Use an ID, such as {}", item.id), "E-NOTFOUND");
            return nullptr;
        }
        found = &item;
    }
    if (found == nullptr) {
        block.note(field, std::format("The project has no {} \"{}\"", kind, wanted),
                   std::format("Known here: {}", known.empty() ? "none" : known), "E-NOTFOUND");
    }
    return found;
}

fs::path file_of(Block& block, const std::string& field, const Item& item, const Surroundings& project) {
    const auto path = project.folder / item.file;
    std::error_code ignored;
    if (!item.file.empty() && fs::is_regular_file(path, ignored)) return path;
    block.note(field, std::format("The file of \"{}\" is gone: {}", item.name, path.string()),
               "Import it again", "E-NOTFOUND");
    return {};
}

namespace {

void read_part(Block& top, Study& study, const fs::path& folder, const Surroundings& project) {
    auto part = top.block("part");
    if (!part) return;
    if (part->has("item")) {
        if (const auto* item = item_in(*part, "item", "part", project)) {
            study.part = item->name;
            study.shape = file_of(*part, "item", *item, project);
            study.units = item->settings.value("units", "");
            for (const char* fact : {"source", "licence"}) {
                const auto text = item->settings.value(fact, "");
                if (!text.empty()) study.credit += (study.credit.empty() ? "" : ", ") + text;
            }
            if (study.units.empty()) {
                part->note("item", std::format("The unit of \"{}\" is not known", item->name),
                           "Set it for the part", "E-UNIT");
            }
        }
    } else {
        study.part = part->text("name");
        study.shape = path_of(*part, "file", folder);
        study.units = part->text("units");
        study.credit = part->text("credit");
    }
    part->finish();
}

/// Settings that only this mesher has.
void read_own_settings(Block& mesh, Study& study) {
    if (!mesh.has(study.mesher)) return;
    const auto own = mesh.table(study.mesher);
    if (own.is_null()) return;
    for (const auto& [name, value] : own.items()) {
        study.mesher_own[name] = value.is_string() ? value.get<std::string>() : value.dump();
    }
}

void read_mesh(Block& top, Study& study, const fs::path& folder, const Surroundings& project) {
    if (const auto meshers = offered_tools(ToolJob::kMesher); !meshers.empty()) {
        study.mesher = meshers.front();
    }
    auto mesh = top.block("mesh");
    if (!mesh) return;
    if (mesh->has("item")) {
        if (const auto* item = item_in(*mesh, "item", "mesh", project))
            study.mesh_file = file_of(*mesh, "item", *item, project);
    } else {
        study.mesh_file = path_of(*mesh, "file", folder);
        study.size_m = mesh->quantity("size");
        study.max_change_m = mesh->quantity("max_change");
    }
    study.mesher = mesh->text("mesher");
    read_own_settings(*mesh, study);
    study.allow_holes = mesh->flag("allow_holes");
    mesh->finish();
}

void read_regions(Block& top, Study& study) {
    auto regions = top.block("regions");
    if (!regions) return;
    for (const auto& name : regions->names()) {
        auto region = regions->block(name);
        if (!region) continue;
        const auto shares = region->row("along");
        region->finish();
        study.regions.push_back({name, {0.0, 1.0}});
        if (!shares) continue;
        study.regions.back().second = {shares->at(0), shares->at(1)};
        if (shares->at(0) >= shares->at(1)) {
            region->note("along", "This is not a piece of the length",
                         "Give two shares, such as [0, 0.1] for the lowest tenth");
        }
    }
}

void read_value(Block& block, const std::string& name, Study& study) {
    if (auto entry = block.block(name)) {
        study.values[name] = {entry->quantity("value"), entry->raw("value"), entry->text("source"),
                              entry->text("uncertainty")};
        entry->finish();
    } else if (const auto text = block.standard(name); !text.empty()) {
        study.values[name] = {std::stod(text), text, "default of the program", ""};
    }
}

void read_material(Block& top, Study& study) {
    auto material = top.block("material");
    if (!material) return;
    study.material = material->text("name");
    read_value(*material, "density", study);
    if (auto mechanical = material->block("mechanical")) {
        study.models = mechanical->words("model");
        if (auto values = mechanical->block("parameters")) {
            for (const char* name :
                 {"youngs_modulus", "poisson_ratio", "active_stress", "force_length_width"}) {
                read_value(*values, name, study);
            }
            values->finish();
            const auto ratio = study.values.find("poisson_ratio");
            if (ratio != study.values.end() && ratio->second.si > kLocking) {
                values->note_at_name(
                    "poisson_ratio",
                    std::format("Above {:g}, our elements are much too stiff, by 9 to 36 % in our own trials",
                                kLocking),
                    "Use a lower value, or do not trust the forces", false);
            }
        }
        mechanical->finish();
    }
    if (auto limits = material->block("valid_for")) {
        if (const auto strain = limits->row("strain")) {
            const double low = strain->front(), high = strain->back();
            if (-1.0 <= low && low <= 0.0 && high >= 0.0) {
                study.valid_strain = {low, high};
            } else {
                limits->note("strain", "This is not a range with the part at rest in it",
                             "Give shares of the length, such as [-0.3, 0.6]");
            }
        }
        limits->finish();
    }
    material->finish();
}

/// The name of a region. It must exist.
std::string region_of(Block& block, const std::string& name, const Study& study) {
    auto wanted = block.text(name);
    std::string known;
    for (const auto& region : study.regions) {
        if (region.first == wanted) return wanted;
        known += (known.empty() ? "" : ", ") + region.first;
    }
    if (!wanted.empty()) {
        block.note(name, std::format("There is no region \"{}\"", wanted),
                   std::format("Known regions: {}", known.empty() ? "none" : known), "E-NOTFOUND");
    }
    return wanted;
}

void read_fibres(Block& top, Study& study) {
    auto fibres = top.block("fibres");
    if (!fibres) return;
    study.fibres_start = region_of(*fibres, "start", study);
    study.fibres_end = region_of(*fibres, "end", study);
    if (!study.fibres_start.empty() && study.fibres_start == study.fibres_end) {
        fibres->note("end", "Fibres start and end in the same region", "Name two regions");
    }
    fibres->finish();
}

/// Answers false when the kind is not known.
bool read_condition(Block& one, Study& study, int& activations) {
    const auto kind = one.text("kind");
    if (kind.empty()) return false;
    if (kind == "activation") {
        study.activation = one.quantity("value");
        if (++activations == 2) one.note("kind", "There are two activations", "Remove one");
        if (!study.is_active()) {
            one.note("kind", std::format("The material has no {}", kActive),
                     "Remove it, or change the model");
        }
    } else {
        Condition condition{kind, region_of(one, "where", study), {}};
        if (kind != "hold") {
            if (const auto value = one.row("value")) std::ranges::copy(*value, condition.value.begin());
        }
        study.conditions.push_back(std::move(condition));
    }
    one.finish();
    return true;
}

/// Nothing is noted about a study without it, for it then does what studies always did.
void read_save(Block& step, Study& study) {
    if (!step.has("save")) return;
    auto save = step.block("save");
    if (!save) return;
    if (save->has("every_steps")) study.save.every_steps = save->whole("every_steps");
    if (save->has("every")) study.save.every_s = save->quantity("every");
    if (save->has("at")) study.save.at_s = save->row("at").value_or(std::vector<double>());
    save->finish();
}

void read_step(Block& top, Study& study) {
    auto steps = top.list("steps");
    if (steps.size() != 1) {
        if (top.has("steps")) {
            top.note_at_name("steps", std::format("There are {} steps", steps.size()),
                             "Only one can be run so far");
        }
        return;
    }
    auto& step = steps[0];
    study.step = step.text("id");
    study.solver = step.text("solver");
    study.physics = step.words("physics");
    if (study.physics.empty()) study.physics = {"structure"};  // the standard
    if (auto settings = step.block("settings")) {
        study.steps = settings->whole("steps");
        settings->finish();
    }
    study.raw = step.table("raw");
    if (study.raw.is_null() && step.has(study.solver)) {
        study.raw_name = study.solver;
        study.raw = step.table(study.solver);
    }
    read_save(step, study);
    int activations = 0;
    bool all_known = true;
    for (auto& one : step.list("conditions")) all_known &= read_condition(one, study, activations);
    if (step.has("conditions") && all_known) validate_study(study, step, activations > 0);
    step.finish();
}

/// For a study that does not say it: as the user has set it, or else one, so that runs can be repeated.
int usual_cores(int standard) {
    const auto wanted = settings::read_setting("computing.cores");
    if (!wanted || wanted.value().level == "default") return standard;
    const int cores = static_cast<int>(wanted.value().value.get<double>());
    return std::clamp(cores > 0 ? cores : cores_here() - 1, 1, std::max(1, cores_here()));
}

void read_resources(Block& top, Study& study) {
    auto limits = top.block("resources");
    if (!limits || !limits->has("cores")) study.cores = usual_cores(study.cores);
    if (!limits) return;
    if (limits->has("cores")) study.cores = limits->whole("cores");
    if (const int here = cores_here(); study.cores > here) {
        limits->note_at_name("cores", std::format("This computer has only {}", here), "They are all used",
                             false);
        study.cores = here;
    }
    study.time_s = limits->quantity("time");
    limits->finish();
}

Reading only_problem(int line, std::string text, std::string fix) {
    Reading reading;
    reading.problems.push_back({{"E-CONFIG", std::move(text), std::move(fix)}, line, "the file", true});
    return reading;
}

bool is_utf8(const std::string& text) {
    try {
        static_cast<void>(Json(text).dump());
        return true;
    } catch (const Json::type_error&) {
        return false;
    }
}

}  // namespace

bool Study::is_active() const { return std::ranges::find(models, kActive) != models.end(); }

std::size_t Reading::mistakes() const {
    return static_cast<std::size_t>(std::ranges::count(problems, true, &Mistake::stops));
}

int cores_here() {
    cpu_set_t usable;
    return ::sched_getaffinity(0, sizeof usable, &usable) == 0 ? CPU_COUNT(&usable) : 1;
}

bool is_file_name(const std::string& text) {
    return !text.empty() && std::ranges::all_of(text, [](char c) {
        const bool letter =
            (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || static_cast<unsigned char>(c) > 127;
        return letter || (c >= '0' && c <= '9') || c == '-' || c == '_';
    });
}

fs::path anatomy_folder() {
    if (const char* chosen = std::getenv("MATRIX_ANATOMY"); chosen != nullptr && *chosen != '\0') {
        return fs::absolute(chosen);
    }
    std::error_code ignored;
    const auto here = fs::current_path(ignored);
    for (auto up = here;; up = up.parent_path()) {
        if (fs::is_directory(up / ".anatomy", ignored)) return up / ".anatomy";
        if (up == up.parent_path()) return here / ".anatomy";
    }
}

Outcome<Reading> read_study(const fs::path& file, const Surroundings& project) {
    const auto text = files::read_all(file);
    if (!text) return text.problem();
    if (!is_utf8(text.value())) {
        return Problem{"E-READ", std::format("{} is not a text file in UTF-8", file.string()),
                       "Check its name, or save it as UTF-8"};
    }
    std::vector<YAML::Node> documents;
    try {
        documents = YAML::LoadAll(text.value());
    } catch (const YAML::DeepRecursion& error) {
        return only_problem(std::max(1, error.mark.line + 1), "Blocks lie in each other hundreds of times",
                            "Start from examples/");
    } catch (const YAML::Exception& error) {
        return only_problem(std::max(1, error.mark.line + 1),
                            std::format("This is not correct YAML: {}", error.msg), "Correct it");
    }
    if (documents.empty() || !documents[0].IsMap()) {
        return only_problem(1, "This holds no fields", "Start from examples/");
    }
    if (documents.size() > 1) {
        return only_problem(1, "This holds more than one document", "Keep only one, and remove the line ---");
    }

    Findings found;
    Reading reading;
    auto& study = reading.study;
    const bool has_parts =
        std::ranges::any_of(std::array{"parts", "model_file", "space"},
                            [&](const char* name) { return documents[0][name].IsDefined(); });
    Block top(found, documents[0], has_parts ? setup_fields() : study_fields(), "");
    if (const auto number = top.raw("format"); !number.empty() && number != "1") {
        top.note("format", std::format("Format \"{}\" is not known", number),
                 "Use 1, or a newer version of The Matrix", "E-VERSION");
    } else {
        static_cast<void>(top.text("format"));
    }
    study.name = top.text("study");
    // In a project, runs have folders with names of their own.
    if (project.folder.empty() && !study.name.empty() && !is_file_name(study.name)) {
        top.note("study", "This name is also used for a folder", "Use letters, digits, - and _");
    }
    study.description = top.text("description");
    const auto folder = fs::absolute(file).parent_path();
    if (has_parts) {
        read_setup(top, study, folder, project);
    } else {
        read_part(top, study, folder, project);
        read_mesh(top, study, folder, project);
        read_regions(top, study);
        read_material(top, study);
        read_fibres(top, study);
        read_step(top, study);
    }
    read_resources(top, study);
    top.finish();
    std::ranges::stable_sort(found.problems, {}, &Mistake::line);
    reading.problems = std::move(found.problems);
    reading.defaults = std::move(found.defaults);
    return reading;
}

}  // namespace matrix::validation
