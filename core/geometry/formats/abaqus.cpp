#include <algorithm>
#include <map>
#include <set>

#include "core/geometry/formats/formats.hpp"
#include "core/geometry/formats/text.hpp"

namespace matrix::geometry::formats {
namespace {

/// Abaqus's sides S1 to S4 of an element with four corners, by the corner that is not on them.
constexpr std::array<int, 4> kOpposite{3, 2, 0, 1};

/// A keyword line, such as *Elset, elset="low tendon", generate.
struct Keyword {
    std::string name;
    std::map<std::string, std::string> settings;

    [[nodiscard]] std::string setting(const std::string& key) const {
        const auto found = settings.find(key);
        return found == settings.end() ? "" : found->second;
    }
};

std::string without_quotes(std::string_view text) {
    text = trim(text);
    if (text.size() > 1 && text.front() == '"' && text.back() == '"') text = text.substr(1, text.size() - 2);
    return std::string(text);
}

std::vector<std::string_view> fields_of(std::string_view line) {
    std::vector<std::string_view> fields;
    while (!line.empty()) {
        bool quoted = false;
        std::size_t end = 0;
        for (; end < line.size() && (quoted || line[end] != ','); ++end) quoted ^= line[end] == '"';
        if (const auto field = trim(line.substr(0, end)); !field.empty()) fields.push_back(field);
        line.remove_prefix(std::min(end + 1, line.size()));
    }
    return fields;
}

Keyword keyword_of(std::string_view line) {
    Keyword keyword;
    for (const auto field : fields_of(line.substr(1))) {
        const auto equals = field.find('=');
        const auto key = lower(trim(field.substr(0, equals)));
        if (keyword.name.empty()) {
            keyword.name = key;
        } else {
            keyword.settings[key] =
                equals == std::string_view::npos ? "yes" : without_quotes(field.substr(equals + 1));
        }
    }
    return keyword;
}

class Reader {
  public:
    Reader(std::string_view data, const std::string& file) : rest_(data), file_(file) {}

    Outcome<RawMesh> read() {
        std::set<std::string> other_keywords;
        for (auto line = next_line(rest_); line; line = next_line(rest_)) {
            const auto text = trim(*line);
            if (text.empty() || text.starts_with("**")) continue;
            if (text.starts_with("*")) {
                // A long keyword line goes on after a comma.
                std::string whole(text);
                while (whole.ends_with(',')) {
                    const auto more = next_line(rest_);
                    if (!more) break;
                    whole += trim(*more);
                }
                now_ = keyword_of(whole);
                if (auto problem = begin()) return *problem;
            } else if (!row(text)) {
                return damaged(file_, std::format("the line \"{}\" does not fit *{}", text, now_.name));
            }
        }
        if (parts_ > 1) {
            return Problem{"E-READ",
                           std::format("{} holds {} parts, and only one can be read", file_, parts_),
                           "Write each part to its own file"};
        }
        if (const auto problem = resolve()) return *problem;
        return std::move(mesh_);
    }

  private:
    std::optional<Problem> begin() {
        group_ = nullptr;
        if (now_.name == "part") ++parts_;
        if (now_.name == "include") {
            return Problem{"E-READ",
                           std::format("{} takes lines from another file, {}", file_, now_.setting("input")),
                           "Write everything to one file"};
        }
        if (now_.name == "element") {
            type_ = lower(now_.setting("type"));
            for (char& c : type_) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
            if (const auto set = now_.setting("elset"); !set.empty()) group_ = &element_sets_[key(set)];
        } else if (now_.name == "elset") {
            group_ = &element_sets_[key(now_.setting("elset"))];
        } else if (now_.name == "nset") {
            group_ = &point_sets_[key(now_.setting("nset"))];
        } else if (now_.name == "node") {
            if (const auto set = now_.setting("nset"); !set.empty()) group_ = &point_sets_[key(set)];
        } else if (now_.name == "surface") {
            surface_ = now_.setting("name");
            key(surface_);
            const auto type = lower(now_.setting("type"));
            if (!type.empty() && type != "element") {
                ++mesh_.left_out["surfaces that are not made of element sides"];
                now_.name = "skipped surface";
            }
        }
        return std::nullopt;
    }

    bool row(std::string_view line) {
        const auto fields = fields_of(line);
        if (fields.empty()) return true;
        if (now_.name == "node") return node(fields);
        if (now_.name == "element") return element(fields);
        if (now_.name == "elset" || now_.name == "nset") return members(fields);
        if (now_.name == "surface") {
            sides_.push_back(
                {surface_, without_quotes(fields[0]), fields.size() > 1 ? lower(fields[1]) : ""});
            return true;
        }
        if (now_.name == "instance") {
            ++mesh_.left_out["a move or turn of the whole part"];
            return true;
        }
        return true;  // materials, steps, and the rest of a study
    }

    bool node(const std::vector<std::string_view>& fields) {
        RawMesh::Node node{};
        if (fields.size() < 4 || !read_number(fields[0], node.number)) return false;
        for (std::size_t x = 0; x < 3; ++x) {
            if (!read_number(fields[x + 1], node.place[x])) return false;
        }
        mesh_.nodes.push_back(node);
        if (group_ != nullptr) group_->numbers.push_back(node.number);
        return true;
    }

    bool element(std::vector<std::string_view> fields) {
        while (true) {  // an element with many corners goes on in the next line
            const auto next = rest_.find_first_not_of(" \t\r\n");
            if (type_.empty() || !line_goes_on() || next == std::string_view::npos) break;
            const auto more = next_line(rest_);
            const auto rest = fields_of(*more);
            fields.insert(fields.end(), rest.begin(), rest.end());
        }
        std::vector<Number> numbers(fields.size());
        for (std::size_t i = 0; i < fields.size(); ++i) {
            if (!read_number(fields[i], numbers[i])) return false;
        }
        static const std::set<std::string> triangles{"S3",   "S3R",    "CPS3", "CPE3",
                                                     "M3D3", "SFM3D3", "R3D3", "STRI3"};
        const bool is_tet = type_ == "C3D4" || type_ == "C3D4H", is_triangle = triangles.contains(type_);
        if (is_tet) {
            if (numbers.size() != 5) return false;
            mesh_.tets.push_back({numbers[0], {numbers[1], numbers[2], numbers[3], numbers[4]}});
        } else if (is_triangle) {
            if (numbers.size() != 4) return false;
            mesh_.triangles.push_back({numbers[0], {numbers[1], numbers[2], numbers[3]}});
        } else if (type_.starts_with("T3D") || type_.starts_with("B3") || type_.starts_with("MASS") ||
                   type_.starts_with("SPRING") || type_.starts_with("CONN")) {
            ++mesh_.left_out[std::format("lines and single points of type {}", type_)];
            skipped_.insert(numbers[0]);
            return true;
        } else {
            ++mesh_.unusable[std::format("type {}", type_)];
        }
        if (group_ != nullptr) group_->numbers.push_back(numbers[0]);
        return true;
    }

    [[nodiscard]] bool line_goes_on() const {
        const auto consumed = static_cast<std::size_t>(rest_.data() - start_);
        const auto before = std::string_view(start_, consumed);
        return trim(before).ends_with(',');
    }

    bool members(const std::vector<std::string_view>& fields) {
        if (now_.settings.contains("generate")) {
            Number first = 0, last = 0, step = 1;
            if (fields.size() < 2 || !read_number(fields[0], first) || !read_number(fields[1], last) ||
                (fields.size() > 2 && !read_number(fields[2], step)) || step < 1 ||
                last - first > 1'000'000'000) {
                return false;
            }
            for (; first <= last; first += step) group_->numbers.push_back(first);
            return true;
        }
        for (const auto field : fields) {
            Number number = 0;
            if (read_number(field, number)) {
                group_->numbers.push_back(number);
            } else {
                group_->others.push_back(without_quotes(field));
            }
        }
        return true;
    }

    struct Set {
        std::vector<Number> numbers;
        std::vector<std::string> others;  ///< names of sets that belong to this one
    };
    struct Side {
        std::string surface, of, side;
    };

    /// Names count without regard to capitals. The first way of writing one is shown.
    std::string key(const std::string& name) {
        auto result = lower(name);
        names_.try_emplace(result, name);
        return result;
    }

    std::vector<Number> all_of(const std::map<std::string, Set>& sets, const std::string& name, int depth) {
        const auto found = sets.find(lower(name));
        if (found == sets.end() || depth > 20) return {};
        auto numbers = found->second.numbers;
        for (const auto& other : found->second.others) {
            const auto more = all_of(sets, other, depth + 1);
            numbers.insert(numbers.end(), more.begin(), more.end());
        }
        return numbers;
    }

    std::optional<Problem> resolve() {
        for (const auto& [name, set] : element_sets_) {
            auto& elements = mesh_.group(names_[name]).elements;
            for (const auto number : all_of(element_sets_, name, 0)) {
                if (!skipped_.contains(number)) elements.push_back(number);
            }
        }
        for (const auto& [name, set] : point_sets_) {
            mesh_.group(names_[name]).points = all_of(point_sets_, name, 0);
        }
        std::set<Number> triangles;
        for (const auto& triangle : mesh_.triangles) triangles.insert(triangle.number);
        for (const auto& [surface, of, side] : sides_) {
            auto& group = mesh_.group(names_[lower(surface)]);
            Number number = 0;
            const auto numbers = read_number(std::string_view(of), number) ? std::vector{number}
                                                                           : all_of(element_sets_, of, 0);
            if (numbers.empty()) {
                return damaged(file_,
                               std::format("the surface {} names {}, which is not in the file", surface, of));
            }
            for (const auto element : numbers) {
                if (triangles.contains(element)) {
                    group.elements.push_back(element);
                } else if (side.size() == 2 && side[0] == 's' && side[1] >= '1' && side[1] <= '4') {
                    group.sides.emplace_back(element, kOpposite[static_cast<std::size_t>(side[1] - '1')]);
                } else {
                    return damaged(file_,
                                   std::format("the surface {} has an unknown side, {}", surface, side));
                }
            }
        }
        return std::nullopt;
    }

    std::string_view rest_;
    const char* start_ = rest_.data();
    const std::string& file_;
    Keyword now_;
    std::string type_, surface_;
    Set* group_ = nullptr;  ///< a map keeps its members in place
    int parts_ = 0;
    std::map<std::string, Set> element_sets_, point_sets_;
    std::map<std::string, std::string> names_;
    std::set<Number> skipped_;
    std::vector<Side> sides_;
    RawMesh mesh_;
};

std::string list_of(const std::vector<std::int32_t>& numbers) {
    std::string text;
    for (std::size_t i = 0; i < numbers.size(); ++i) {
        const bool ends = i % 16 == 15 || i + 1 == numbers.size();  // no line may hold more
        text += std::format("{}{}", numbers[i] + 1, ends ? "\n" : ", ");
    }
    return text;
}

}  // namespace

Outcome<RawMesh> read_abaqus(std::string_view data, const std::string& file) {
    return Reader(data, file).read();
}

std::string write_abaqus(const Mesh& mesh, std::string_view note) {
    std::string text = std::format("*Heading\n** {}\n*Node\n", note);
    for (std::size_t i = 0; i < mesh.points.size(); ++i) {
        const auto& p = mesh.points[i];
        text += std::format("{}, {}, {}, {}\n", i + 1, p[0], p[1], p[2]);
    }
    text += "*Element, type=C3D4\n";
    std::map<Triangle, std::pair<std::size_t, int>> sides;  // by sorted corners
    const bool has_faces =
        std::ranges::any_of(mesh.regions, [](const Region& r) { return !r.faces.empty(); });
    for (std::size_t i = 0; i < mesh.tets.size(); ++i) {
        const auto& t = mesh.tets[i];
        text += std::format("{}, {}, {}, {}, {}\n", i + 1, t[0] + 1, t[1] + 1, t[2] + 1, t[3] + 1);
        for (std::size_t s = 0; has_faces && s < 4; ++s) {
            const auto& corners = kSides[static_cast<std::size_t>(kOpposite[s])];
            Triangle face{t[corners[0]], t[corners[1]], t[corners[2]]};
            std::ranges::sort(face);
            sides.try_emplace(face, i + 1, static_cast<int>(s) + 1);
        }
    }
    for (const auto& region : mesh.regions) {
        if (!region.tets.empty()) {
            text += std::format("*Elset, elset=\"{}\"\n", region.name) + list_of(region.tets);
        }
        if (!region.points.empty()) {
            text += std::format("*Nset, nset=\"{}\"\n", region.name) + list_of(region.points);
        }
        if (region.faces.empty()) continue;
        text += std::format("*Surface, type=ELEMENT, name=\"{}\"\n", region.name);
        for (auto face : region.faces) {
            std::ranges::sort(face);
            if (const auto side = sides.find(face); side != sides.end()) {
                text += std::format("{}, S{}\n", side->second.first, side->second.second);
            }
        }
    }
    return text;
}

}  // namespace matrix::geometry::formats
