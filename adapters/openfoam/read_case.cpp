#include "adapters/openfoam/read_case.hpp"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <format>
#include <set>

#include "adapters/openfoam/dictionary.hpp"
#include "core/files/atomic_write.hpp"

namespace fs = std::filesystem;

namespace matrix::openfoam {
namespace {

using adapters::SolverTable;
using geometry::Point;

constexpr const char* kEnd = "// ****";  ///< the last line of every complete file

/// Numbers and words of one file, one after another. Any other sign is only a gap.
class Numbers {
  public:
    explicit Numbers(std::string_view text) : text_(text) {}

    /// Goes behind the next such word. Leaves the place if there is none.
    bool find(std::string_view word) {
        const auto found = text_.find(word, at_);
        if (found == std::string_view::npos) return false;
        at_ = found + word.size();
        return true;
    }
    std::string word() {
        gap();
        const auto start = at_;
        while (at_ < text_.size() &&
               std::string_view(" \t\n;(){}").find(text_[at_]) == std::string_view::npos) {
            ++at_;
        }
        return std::string(text_.substr(start, at_ - start));
    }
    template <class T>
    bool next(T& value) {
        gap();
        const auto* start = text_.data() + at_;
        const auto [end, failed] = std::from_chars(start, text_.data() + text_.size(), value);
        if (failed != std::errc{}) return false;
        at_ += static_cast<std::size_t>(end - start);
        return true;
    }
    template <class T>
    bool fill(std::vector<T>& values) {
        return std::ranges::all_of(values, [this](T& value) { return next(value); });
    }

  private:
    void gap() {
        while (at_ < text_.size() &&
               std::string_view(" \t\r\n();{}").find(text_[at_]) != std::string_view::npos) {
            ++at_;
        }
    }
    std::string_view text_;
    std::size_t at_ = 0;
};

Problem unreadable(const fs::path& path) {
    return {"E-READ", std::format("{} cannot be read", path.string()), "Run the study again"};
}

/// The text behind the head of a file, which holds other numbers.
Outcome<std::string> body_of(const fs::path& path) {
    auto text = files::read_all(path);
    if (!text) return text;
    const auto head = text.value().find("FoamFile");
    const auto end = head == std::string::npos ? 0 : text.value().find('}', head);
    if (end == std::string::npos) return unreadable(path);
    // Then comes a line of stars, and only then the first number
    const auto stars = text.value().find("// *", end);
    const auto start = stars == std::string::npos ? end : text.value().find('\n', stars);
    if (start == std::string::npos) return unreadable(path);
    return text.value().substr(start == 0 ? 0 : start + 1);
}

std::size_t width_of(const std::string& kind) {
    if (kind.find("SymmTensor") != std::string::npos) return 6;
    if (kind.find("SphericalTensor") != std::string::npos) return 1;
    if (kind.find("Tensor") != std::string::npos) return 9;
    return kind.find("Vector") != std::string::npos ? 3 : 1;
}

/// "uniform 3" or "nonuniform List<scalar> 2 (3 4)". A side may also have 0 faces.
bool read_values(Numbers& numbers, std::size_t rows, std::size_t width, std::vector<double>& values) {
    const auto how = numbers.word();
    values.assign(rows * width, 0.0);
    if (how == "uniform") {
        std::vector<double> one(width);
        if (!numbers.fill(one)) return false;
        for (std::size_t n = 0; n < values.size(); ++n) values[n] = one[n % width];
        return true;
    }
    if (how != "nonuniform") return false;
    std::size_t count = 0;
    numbers.word();
    if (!numbers.next(count)) return rows == 0;
    return count == rows && numbers.fill(values);
}

struct CaseField {
    std::string name;
    std::size_t width = 1;
    std::array<int, 7> dimensions{};
    std::vector<double> inner;                         ///< in cells, or on inner faces
    std::map<std::string, std::vector<double>> sides;  ///< by patch, where the file says them
};

Outcome<CaseField> read_field(const fs::path& path, const std::string& kind, std::size_t rows,
                              const std::vector<PatchFaces>& patches) {
    const auto body = body_of(path);
    if (!body) return body.problem();
    CaseField field{.name = path.filename().string(), .width = width_of(kind), .inner = {}, .sides = {}};
    const std::string_view text = body.value();
    Numbers numbers(text);
    if (!numbers.find("dimensions") || !numbers.find("[")) return unreadable(path);
    for (auto& power : field.dimensions) numbers.next(power);
    if (!numbers.find("internalField") || !read_values(numbers, rows, field.width, field.inner)) {
        return unreadable(path);
    }
    const auto sides = text.find("boundaryField", text.find("internalField"));
    if (sides == std::string_view::npos) return field;
    for (const auto& patch : patches) {
        const auto start = text.find("\n    " + patch.word + "\n", sides);
        if (start == std::string_view::npos) continue;
        const auto part = text.substr(start, text.find("\n    }", start) - start);
        const auto value = part.find("\n        value ");
        if (value == std::string_view::npos) continue;
        Numbers own(part.substr(value + 15));
        std::vector<double> values;
        if (read_values(own, patch.count, field.width, values)) field.sides[patch.word] = std::move(values);
    }
    return field;
}

/// OpenFOAM's word for what a file holds, such as volScalarField. Reads only its start.
std::string kind_of(const std::string& text) {
    Numbers numbers(std::string_view(text).substr(0, 2000));
    return numbers.find("class") ? numbers.word() : "";
}

std::vector<fs::path> files_in(const fs::path& folder) {
    std::vector<fs::path> all;
    std::error_code failed;
    for (const auto& entry : fs::directory_iterator(folder, failed)) {
        if (entry.is_regular_file()) all.push_back(entry.path());
    }
    std::ranges::sort(all);
    return all;
}

std::optional<double> as_time(const std::string& name) {
    double time = 0.0;
    const auto [end, failed] = std::from_chars(name.data(), name.data() + name.size(), time);
    if (failed != std::errc{} || end != name.data() + name.size() || time <= 0.0) return std::nullopt;
    return time;
}

std::vector<SavedTime> all_times(const fs::path& folder) {
    std::vector<SavedTime> all;
    std::error_code failed;
    for (const auto& entry : fs::directory_iterator(folder, failed)) {
        const auto time = as_time(entry.path().filename().string());
        if (time && entry.is_directory()) all.push_back({*time, entry.path()});
    }
    std::ranges::sort(all, {}, &SavedTime::time);
    return all;
}

/// Names of the files that were written to their end.
std::set<std::string> complete_files(const fs::path& folder) {
    std::set<std::string> names;
    for (const auto& path : files_in(folder)) {
        const auto text = files::read_all(path);
        if (text && text.value().rfind(kEnd) != std::string::npos) names.insert(path.filename().string());
    }
    return names;
}

/// Our name and unit for a field, and what turns it into SI units.
struct Shown {
    std::string name;
    double factor = 1.0;
};

std::string unit_of(const std::array<int, 7>& powers) {
    constexpr std::array<const char*, 7> units{"kg", "m", "s", "K", "mol", "A", "cd"};
    std::string above, below;
    for (std::size_t n = 0; n < units.size(); ++n) {
        const int power = std::abs(powers[n]);
        if (power == 0) continue;
        auto& place = powers[n] > 0 ? above : below;
        place +=
            (place.empty() ? "" : "*") + std::string(units[n]) + (power > 1 ? std::format("^{}", power) : "");
    }
    if (below.empty()) return above;
    const auto low = below.find('*') == std::string::npos ? below : "(" + below + ")";
    return (above.empty() ? "1" : above) + "/" + low;
}

Shown shown(const CaseField& field, double density) {
    if (field.name == "U") return {"velocity (m/s)"};
    if (field.name == "T") return {"temperature (K)"};
    // Divided by the density in these solvers
    const bool kinematic = field.dimensions == std::array<int, 7>{0, 2, -2, 0, 0, 0, 0};
    if (field.name == "p" && kinematic) return {"pressure (Pa)", density};
    if (field.name == "p_rgh" && kinematic) return {"pressure without weight (Pa)", density};
    const auto unit = unit_of(field.dimensions);
    return {unit.empty() ? field.name : std::format("{} ({})", field.name, unit)};
}

// ---- Tables ----

/// What passes each side at the saved moments, from the fields of the solver itself.
class Passing {
  public:
    Passing(const FlowCase& flow, const CaseMesh& mesh)
        : flow_(flow), mesh_(mesh), sizes_(geometry::measure(mesh.cells)) {
        volume.name = "flow";
        heat.name = "heat";
        volume.columns = heat.columns = {flow.steady ? "round" : "time (s)"};
        for (const auto& patch : mesh.patches) {
            volume.columns.push_back(std::format("{} (m^3/s)", name_of(patch)));
            heat.columns.push_back(std::format("{} (W)", name_of(patch)));
        }
    }

    /// Into the space is positive.
    void add(double time, const CaseField& through, const CaseField* warmth, const CaseField* whirls) {
        std::vector<double> volumes{time}, heats{time};
        for (const auto& patch : mesh_.patches) {
            const auto found = through.sides.find(patch.word);
            double sum = 0.0;
            if (found != through.sides.end()) {
                for (const double one : found->second) sum -= one;
            }
            volumes.push_back(sum);
            if (warmth != nullptr) heats.push_back(heat_through(patch, found, through, *warmth, whirls));
        }
        volume.rows.push_back(std::move(volumes));
        if (warmth != nullptr) heat.rows.push_back(std::move(heats));
    }

    SolverTable volume, heat;

  private:
    using Side = std::map<std::string, std::vector<double>>::const_iterator;

    [[nodiscard]] std::string name_of(const PatchFaces& faces) const {
        const auto found = std::ranges::find(flow_.patches, faces.word, &Patch::word);
        return found == flow_.patches.end() ? faces.word : found->name;
    }

    /// Carried by the fluid, and led through the side. Counted from the temperature at the start.
    [[nodiscard]] double heat_through(const PatchFaces& patch, Side carried, const CaseField& through,
                                      const CaseField& warmth, const CaseField* whirls) const {
        const auto known = warmth.sides.find(patch.word);
        if (known == warmth.sides.end()) return 0.0;  // nothing is led through, and nothing passes
        const auto thick = whirls == nullptr ? warmth.sides.end() : whirls->sides.find(patch.word);
        const bool has_thick = whirls != nullptr && thick != whirls->sides.end();
        const double stored = flow_.value("density") * flow_.value("heat_capacity");
        const double leads = flow_.value("conductivity") / stored;
        double sum = 0.0;
        for (std::size_t n = 0; n < patch.count; ++n) {
            const auto face = patch.first + n;
            const auto cell = static_cast<std::size_t>(mesh_.cells.cells[face][0]);
            const double side_K = known->second[n];
            const auto& area = sizes_.face_area[face];
            const double size = length(area);
            const double away = dot(area, sizes_.face_middle[face] - sizes_.cell_middle[cell]) / size;
            const double spreads = leads + (has_thick ? thick->second[n] : 0.0);
            sum += spreads * size * (side_K - warmth.inner[cell]) / away;
            if (carried != through.sides.end()) sum -= carried->second[n] * (side_K - flow_.space.start_K);
        }
        return stored * sum;
    }

    const FlowCase& flow_;
    const CaseMesh& mesh_;
    geometry::CellSizes sizes_;
};

/// Joins the pieces that each start of the solver wrote. A later start wins from its first time on.
std::vector<std::vector<double>> joined_rows(const fs::path& output, const std::string& file) {
    std::vector<std::vector<double>> rows;
    std::vector<std::pair<double, fs::path>> starts;
    std::error_code failed;
    for (const auto& entry : fs::directory_iterator(output, failed)) {
        const auto name = entry.path().filename().string();
        starts.emplace_back(name == "0" ? 0.0 : as_time(name).value_or(-1.0), entry.path() / file);
    }
    std::ranges::sort(starts);
    for (const auto& [start, path] : starts) {
        const auto text = files::read_all(path);
        if (start < 0.0 || !text) continue;
        for (auto& row : read_numbers(text.value())) {
            while (!rows.empty() && rows.back()[0] >= row[0]) rows.pop_back();
            rows.push_back(std::move(row));
        }
    }
    return rows;
}

SolverTable force_on(const Patch& patch, const FlowCase& flow, const fs::path& case_folder) {
    const auto output = case_folder / "postProcessing" / ("force_" + patch.word);
    SolverTable table{"force on " + patch.name,
                      {flow.steady ? "round" : "time (s)", "x (N)", "y (N)", "z (N)", "of pressure x (N)",
                       "of pressure y (N)", "of pressure z (N)", "of friction x (N)", "of friction y (N)",
                       "of friction z (N)"},
                      {}};
    for (auto& row : joined_rows(output, "force.dat")) {
        if (row.size() == table.columns.size()) table.rows.push_back(std::move(row));
    }
    return table;
}

/// Of all parts of a run that was stopped and went on.
std::string all_messages(const fs::path& run_folder) {
    std::string all;
    for (int part = 1;; ++part) {
        const auto text = files::read_all(run_folder / std::format("messages-{}.txt", part));
        if (!text) break;
        all += text.value() + "\n";
    }
    const auto last = files::read_all(run_folder / adapters::Solver::kMessages);
    return last ? all + last.value() : all;
}

SolverTable residuals_of(const FlowCase& flow, const fs::path& run_folder) {
    SolverTable table{"residuals", {flow.steady ? "round" : "time (s)"}, {}};
    const auto printed = read_messages(all_messages(run_folder));
    for (const auto& row : printed.rows) {
        for (const auto& [name, value] : row.values) {
            if (std::ranges::find(table.columns, name) == table.columns.end()) table.columns.push_back(name);
        }
    }
    for (const auto& row : printed.rows) {
        std::vector<double> values(table.columns.size(), std::nan(""));
        values[0] = row.time;
        for (const auto& [name, value] : row.values) {
            values[static_cast<std::size_t>(std::ranges::find(table.columns, name) - table.columns.begin())] =
                value;
        }
        if (row.values.empty()) continue;
        while (!table.rows.empty() && table.rows.back()[0] >= row.time) table.rows.pop_back();
        table.rows.push_back(std::move(values));
    }
    return table;
}

}  // namespace

std::vector<std::vector<double>> read_numbers(const std::string& text) {
    std::vector<std::vector<double>> rows;
    std::size_t start = 0;
    while (start < text.size()) {
        const auto end = text.find('\n', start);
        if (end == std::string::npos) break;  // a line that is still being written
        const auto line = std::string_view(text).substr(start, end - start);
        start = end + 1;
        if (line.starts_with('#')) continue;
        Numbers numbers(line);
        std::vector<double> row;
        for (double value = 0.0; numbers.next(value);) row.push_back(value);
        if (!row.empty()) rows.push_back(std::move(row));
    }
    return rows;
}

Printed read_messages(std::string_view text) {
    Printed printed;
    std::size_t start = 0;
    while (start < text.size()) {
        const auto end = std::min(text.find('\n', start), text.size());
        if (end == text.size()) break;  // cut
        const auto line = text.substr(start, end - start);
        start = end + 1;
        Numbers numbers(line);
        double value = 0.0;
        if (line.starts_with("Goal = ") && numbers.find("= ") && numbers.next(value)) {
            printed.goal = value;
        } else if (line.starts_with("Time = ") && numbers.find("= ") && numbers.next(value)) {
            printed.rows.push_back({value, {}});
        } else if (numbers.find("Solving for ") && !printed.rows.empty()) {
            auto name = numbers.word();
            if (name.ends_with(',')) name.pop_back();
            auto& values = printed.rows.back().values;
            const bool known =
                std::ranges::any_of(values, [&](const auto& one) { return one.first == name; });
            if (!known && numbers.find("Initial residual = ") && numbers.next(value)) {
                values.emplace_back(name, value);
            }
        }
    }
    return printed;
}

std::vector<SavedTime> saved_times(const fs::path& case_folder) {
    std::vector<SavedTime> good;
    std::set<std::string> needed;
    for (const auto& one : all_times(case_folder)) {
        const auto names = complete_files(one.folder);
        if (needed.empty()) needed = names;  // the first one was written before any later one began
        const bool whole = names.contains("U") && std::ranges::includes(names, needed) &&
                           names.size() == files_in(one.folder).size() &&
                           fs::exists(one.folder / "uniform" / "time");
        if (whole) good.push_back(one);
    }
    return good;
}

void remove_cut_times(const fs::path& case_folder) {
    const auto good = saved_times(case_folder);
    for (const auto& one : all_times(case_folder)) {
        if (std::ranges::find(good, one.folder, &SavedTime::folder) != good.end()) continue;
        std::error_code ignored;
        fs::remove_all(one.folder, ignored);
    }
}

Outcome<CaseMesh> read_case_mesh(const fs::path& case_folder) {
    const auto folder = case_folder / "constant" / "polyMesh";
    CaseMesh mesh;
    auto& cells = mesh.cells;
    const auto points = body_of(folder / "points"), faces = body_of(folder / "faces"),
               owner = body_of(folder / "owner"), neighbour = body_of(folder / "neighbour"),
               sides = body_of(folder / "boundary");
    for (const auto* part : {&points, &faces, &owner, &neighbour, &sides}) {
        if (!*part) return part->problem();
    }
    std::size_t count = 0;
    Numbers corner(points.value());
    if (!corner.next(count)) return unreadable(folder / "points");
    cells.points.resize(count);
    for (auto& point : cells.points) {
        for (auto& value : point) {
            if (!corner.next(value)) return unreadable(folder / "points");
        }
    }
    Numbers face(faces.value());
    if (!face.next(count)) return unreadable(folder / "faces");
    for (std::size_t f = 0; f < count; ++f) {
        std::size_t width = 0;
        if (!face.next(width) || width > 1000) return unreadable(folder / "faces");
        for (std::size_t n = 0; n < width; ++n) {
            std::int32_t point = 0;
            if (!face.next(point) || point < 0 || static_cast<std::size_t>(point) >= cells.points.size()) {
                return unreadable(folder / "faces");
            }
            cells.corners.push_back(point);
        }
        cells.ends.push_back(static_cast<std::int64_t>(cells.corners.size()));
    }
    std::vector<std::int32_t> from(count);
    Numbers first(owner.value()), second(neighbour.value());
    std::size_t inner = 0;
    if (!first.next(count) || count != from.size() || !first.fill(from) || !second.next(inner) ||
        inner > count) {
        return unreadable(folder / "owner");
    }
    std::vector<std::int32_t> to(inner);
    if (!second.fill(to)) return unreadable(folder / "neighbour");
    for (std::size_t f = 0; f < count; ++f) {
        cells.cells.push_back({from[f], f < inner ? to[f] : -1});
        cells.count = std::max({cells.count, static_cast<std::size_t>(from[f]) + 1,
                                f < inner ? static_cast<std::size_t>(to[f]) + 1 : 0});
    }
    auto text = sides.value();
    std::ranges::replace(text, '(', ' ');  // the list of sides has the form of a block
    std::ranges::replace(text, ')', ' ');
    const auto start = text.find_first_not_of(" \n\t0123456789", text.find_first_of("0123456789"));
    const auto stop = std::min(text.rfind(kEnd), text.size());
    const auto entries = start < stop
                             ? read_entries(std::string_view(text).substr(start, stop - start), "boundary")
                             : Outcome<Json>(Json::object());
    if (!entries) return entries.problem();
    for (const auto& [name, side] : entries.value().items()) {
        PatchFaces patch{.word = name};
        if (!Numbers(side.value("startFace", "")).next(patch.first) ||
            !Numbers(side.value("nFaces", "")).next(patch.count) || patch.first + patch.count > count) {
            return unreadable(folder / "boundary");
        }
        mesh.patches.push_back(patch);
    }
    return mesh;
}

Outcome<adapters::SolverResults> read_flow(const FlowCase& flow, const fs::path& run_folder) {
    const auto case_folder = run_folder / kCaseFolder;
    auto mesh = read_case_mesh(case_folder);
    if (!mesh) return mesh.problem();
    const auto times = saved_times(case_folder);
    if (times.empty()) {
        return Problem{"E-RESULT", "Nothing was saved yet", "Let it run longer, or save more often"};
    }
    auto& cells = mesh.value().cells;
    Passing passing(flow, mesh.value());
    std::size_t inner = 0;
    while (inner < cells.cells.size() && cells.cells[inner][1] >= 0) ++inner;
    adapters::SolverResults results;
    for (const auto& [time, folder] : times) {
        std::map<std::string, CaseField> read;
        adapters::SolverResults::Moment moment{.time_s = time, .fields = {}};
        for (const auto& path : files_in(folder)) {
            const auto text = files::read_all(path);
            const auto kind = text ? kind_of(text.value()) : "";
            const bool on_faces = path.filename() == "phi" && kind == "surfaceScalarField";
            const bool in_cells = kind.starts_with("vol") && kind.find("Internal") == std::string::npos;
            if (!on_faces && !in_cells) continue;
            auto field = read_field(path, kind, on_faces ? inner : cells.count, mesh.value().patches);
            if (!field) return field.problem();
            read[field.value().name] = std::move(field.value());
        }
        for (const auto& [name, field] : read) {
            if (name == "phi") continue;
            const auto [title, factor] = shown(field, flow.value("density"));
            geometry::Field ours{
                .name = title, .on_points = false, .width = field.width, .values = field.inner};
            for (auto& value : ours.values) value *= factor;
            moment.fields.push_back(std::move(ours));
        }
        const auto at = [&](const char* name) { return read.contains(name) ? &read.at(name) : nullptr; };
        if (const auto* phi = at("phi"))
            passing.add(time, *phi, flow.has_heat ? at("T") : nullptr, at("alphat"));
        results.moments.push_back(std::move(moment));
    }
    results.tables.push_back(std::move(passing.volume));
    if (flow.has_heat) results.tables.push_back(std::move(passing.heat));
    for (const auto& patch : flow.patches) {
        if (patch.kind == "part") results.tables.push_back(force_on(patch, flow, case_folder));
    }
    results.tables.push_back(residuals_of(flow, run_folder));
    results.cells = std::move(cells);
    return results;
}

}  // namespace matrix::openfoam
