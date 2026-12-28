#include "core/results/reader.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <format>
#include <limits>
#include <map>
#include <string_view>

#include "core/commands/closest.hpp"

namespace matrix::results {
namespace {

namespace fs = std::filesystem;
using geometry::Tet;

/// The head of one block of numbers in a .vtu file.
struct Block {
    std::string name, type, within;  ///< within: Points, Cells, PointData, or CellData
    std::size_t width = 1;
    std::size_t start = 0;  ///< of its numbers
    std::size_t bytes = 0;
};

std::string attribute(std::string_view tag, const std::string& name) {
    const std::string mark = " " + name + "=\"";
    const auto at = tag.find(mark);
    if (at == std::string_view::npos) return "";
    const auto start = at + mark.size();
    return std::string(tag.substr(start, tag.find('"', start) - start));
}

std::string plain(std::string text) {
    for (const auto& [mark, letter] :
         {std::pair("&lt;", "<"), {"&gt;", ">"}, {"&quot;", "\""}, {"&amp;", "&"}}) {
        for (auto at = text.find(mark); at != std::string::npos; at = text.find(mark, at + 1)) {
            text.replace(at, std::strlen(mark), letter);
        }
    }
    return text;
}

std::size_t whole(const std::string& text) {
    return !text.empty() && std::ranges::all_of(text, [](char c) { return c >= '0' && c <= '9'; }) &&
                   text.size() < 18
               ? std::stoull(text)
               : 0;
}

/// Our own files hold their numbers as raw blocks after the XML. Other layouts are left to ParaView.
Outcome<std::vector<Block>> read_blocks(const std::string& data, const std::string& name) {
    const Problem other{"E-READ", std::format("{} is not one of our result files", name),
                        "Open it with ParaView: matrix view FILE"};
    const Problem damaged{"E-RESULT", std::format("{} is not complete", name), "Run the study again"};
    const auto appended = data.find("<AppendedData encoding=\"raw\">");
    if (!data.starts_with("<?xml") || data.find("type=\"UnstructuredGrid\"") == std::string::npos ||
        data.find("header_type=\"UInt64\"") == std::string::npos ||
        data.find("compressor=") != std::string::npos) {
        return other;
    }
    if (appended == std::string::npos)
        return data.find("format=\"appended\"") != std::string::npos ? damaged : other;
    const auto base = data.find('_', appended) + 1;
    const std::string_view head = std::string_view(data).substr(0, appended);

    std::vector<Block> blocks;
    std::string within;
    for (auto at = head.find('<'); at != std::string_view::npos; at = head.find('<', at + 1)) {
        const auto tag = head.substr(at, head.find('>', at) - at);
        for (const std::string_view group : {"Points", "Cells", "PointData", "CellData"}) {
            if (tag.starts_with("<") &&
                (tag.substr(1) == group || tag.substr(1).starts_with(std::string(group) + " "))) {
                within = group;
            }
        }
        if (!tag.starts_with("<DataArray")) continue;
        if (attribute(tag, "format") != "appended") return other;
        Block block{.name = plain(attribute(tag, "Name")), .type = attribute(tag, "type"), .within = within};
        block.width = std::max<std::size_t>(whole(attribute(tag, "NumberOfComponents")), 1);
        const auto place = base + whole(attribute(tag, "offset"));
        std::uint64_t bytes = 0;
        if (place > data.size() || data.size() - place < sizeof bytes) return damaged;
        std::memcpy(&bytes, data.data() + place, sizeof bytes);
        block.start = place + sizeof bytes;
        if (bytes > data.size() - block.start) return damaged;
        block.bytes = bytes;
        blocks.push_back(block);
    }
    return blocks;
}

template <class T>
std::vector<T> numbers(const std::string& data, const Block& block) {
    std::vector<T> list(block.bytes / sizeof(T));
    std::memcpy(list.data(), data.data() + block.start, list.size() * sizeof(T));
    return list;
}

}  // namespace

Outcome<Run> Run::open(const fs::path& path) {
    Run run;
    std::error_code failed;
    if (fs::is_directory(path, failed)) {
        run.folder_ = path;
        run.file_ = path / "result.vtu";
        if (!fs::exists(run.file_)) {
            const auto error = files::read_all(path / "error.json");
            const Json why = error ? Json::parse(error.value(), nullptr, false) : Json();
            return Problem{
                "E-RESULT",
                why.is_object() ? std::format("The run failed: {}", why.value("what", ""))
                                : std::format("{} holds no results", path.string()),
                why.is_object() ? why.value("next", "Run it again") : "Give the folder of a finished run"};
        }
        if (const auto text = files::read_all(path / "summary.json")) {
            run.summary_ = Json::parse(text.value(), nullptr, false);
            if (!run.summary_.is_object()) {
                return Problem{"E-RESULT", std::format("{} is damaged", (path / "summary.json").string()),
                               "Run the study again"};
            }
        }
    } else {
        run.file_ = path;
        run.folder_ = fs::absolute(path).parent_path();
    }
    auto data = files::read_all(run.file_);
    if (!data) return data.problem();
    run.data_ = std::move(data.value());
    const auto name = run.file_.filename().string();
    const auto blocks = read_blocks(run.data_, name);
    if (!blocks) return blocks.problem();

    const Problem damaged{"E-RESULT", std::format("{} is not complete", name), "Run the study again"};
    std::vector<std::int64_t> corners;
    std::vector<std::uint8_t> kinds;
    for (const auto& block : blocks.value()) {
        if (block.within == "Points" && block.type == "Float64") {
            run.points_.resize(block.bytes / sizeof(Point));
            std::memcpy(run.points_.data(), run.data_.data() + block.start,
                        run.points_.size() * sizeof(Point));
        } else if (block.name == "connectivity" && block.type == "Int32") {
            for (const auto corner : numbers<std::int32_t>(run.data_, block)) corners.push_back(corner);
        } else if (block.name == "connectivity" && block.type == "Int64") {
            corners = numbers<std::int64_t>(run.data_, block);
        } else if (block.name == "types") {
            kinds = numbers<std::uint8_t>(run.data_, block);
        }
    }
    constexpr std::uint8_t kFourSided = 10, kBlock = 12;
    const auto kind = kinds.empty() ? kFourSided : kinds.front();
    if ((kind != kFourSided && kind != kBlock) ||
        std::ranges::any_of(kinds, [&](auto one) { return one != kind; })) {
        return Problem{
            "E-READ",
            std::format("{} holds elements that are not all with four or all with eight corners", name),
            "Open it with ParaView: matrix view FILE"};
    }
    // Six pieces around the line from corner 0 to corner 6 fill a block
    static const std::vector<std::array<std::size_t, 4>> whole_tet{{0, 1, 2, 3}},
        pieces_of_block{{0, 1, 2, 6}, {0, 2, 3, 6}, {0, 3, 7, 6}, {0, 7, 4, 6}, {0, 4, 5, 6}, {0, 5, 1, 6}};
    const auto& pieces = kind == kBlock ? pieces_of_block : whole_tet;
    const std::size_t width = kind == kBlock ? 8 : 4;
    if (run.points_.empty() || kinds.empty() || corners.size() != width * kinds.size()) return damaged;
    for (const auto corner : corners) {
        if (corner < 0 || static_cast<std::size_t>(corner) >= run.points_.size()) return damaged;
    }
    run.pieces_ = pieces.size();
    for (std::size_t cell = 0; cell < kinds.size(); ++cell) {
        for (const auto& piece : pieces) {
            Tet tet{};
            for (std::size_t n = 0; n < 4; ++n) {
                tet[n] = static_cast<std::int32_t>(corners[width * cell + piece[n]]);
            }
            run.elements_.push_back(tet);
        }
    }
    for (const auto& block : blocks.value()) {
        const bool on_points = block.within == "PointData";
        if ((!on_points && block.within != "CellData") || block.type != "Float64") continue;
        FieldInfo info{.name = block.name,
                       .unit = {},
                       .on_points = on_points,
                       .width = block.width,
                       .count = on_points ? run.points_.size() : run.cells()};
        if (block.bytes != info.width * info.count * sizeof(double)) return damaged;
        if (const auto open = info.name.rfind(" ("); open != std::string::npos && info.name.ends_with(')')) {
            info.unit = info.name.substr(open + 2, info.name.size() - open - 3);
            info.name.erase(open);
        }
        run.infos_.push_back(info);
        run.starts_.push_back(block.start);
    }
    return run;
}

std::string Run::id() const { return fs::absolute(folder_).lexically_normal().filename().string(); }

Outcome<Field> Run::field(const std::string& name) const {
    std::vector<std::string> known;
    for (std::size_t i = 0; i < infos_.size(); ++i) {
        const auto& info = infos_[i];
        known.push_back(info.name);
        if (name != info.name && name != info.full_name()) continue;
        Field found{.info = info, .values = std::vector<double>(info.width * info.count)};
        std::memcpy(found.values.data(), data_.data() + starts_[i], found.values.size() * sizeof(double));
        return found;
    }
    std::string all;
    for (const auto& one : known) all += (all.empty() ? "" : ", ") + one;
    return Problem{"E-NOTFOUND", std::format("The run has no field {}{}", name, did_you_mean(name, known)),
                   std::format("Use one of: {}", all)};
}

std::vector<Point> Run::places(bool of_points) const {
    if (of_points) return points_;
    std::vector<Point> centres(cells(), Point{});
    const double share = 0.25 / static_cast<double>(pieces_);
    for (std::size_t i = 0; i < elements_.size(); ++i) {
        for (const auto corner : elements_[i]) {
            centres[cell_of(i)] = centres[cell_of(i)] + share * points_[static_cast<std::size_t>(corner)];
        }
    }
    return centres;
}

Outcome<Field> one_part(const Field& field, const std::string& part) {
    static const std::map<std::size_t, std::vector<std::string>> parts{
        {3, {"x", "y", "z", "size"}}, {6, {"xx", "yy", "zz", "xy", "yz", "xz"}}};
    const std::size_t width = field.info.width;
    if (width == 1 && part.empty()) return field;
    const auto known = parts.find(width);
    const auto wanted = part.empty() && width == 3 ? std::string("size") : part;
    const auto place = known == parts.end()
                           ? std::ptrdiff_t{0}
                           : std::ranges::find(known->second, wanted) - known->second.begin();
    if (known == parts.end() || static_cast<std::size_t>(place) == known->second.size()) {
        std::string all;
        if (known != parts.end()) {
            for (const auto& one : known->second) all += (all.empty() ? "" : ", ") + one;
        }
        return Problem{"E-INPUT",
                       width == 1
                           ? std::format("{} has only one number, not a part {}", field.info.name, part)
                       : part.empty() ? std::format("{} has {} numbers at each place", field.info.name, width)
                                      : std::format("{} has no part {}", field.info.name, part),
                       width == 1 ? "Leave the part out" : std::format("Choose a part: {}", all)};
    }
    Field one{.info = field.info, .values = std::vector<double>(field.info.count)};
    one.info.name += " " + wanted;
    one.info.width = 1;
    for (std::size_t i = 0; i < one.values.size(); ++i) {
        const double* row = &field.values[i * width];
        one.values[i] = wanted == "size" ? std::hypot(row[0], row[1], row[2]) : row[place];
    }
    return one;
}

}  // namespace matrix::results
