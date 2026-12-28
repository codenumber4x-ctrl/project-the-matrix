#include <algorithm>
#include <cmath>
#include <format>
#include <map>

#include "core/results/reader.hpp"

namespace matrix::results {
namespace {

using geometry::Tet;

/// Shares of the four corners in a place. All are positive inside.
std::array<double, 4> shares_in(const std::vector<Point>& points, const Tet& tet, const Point& place) {
    const auto corner = [&](std::size_t i) { return points[static_cast<std::size_t>(tet[i])]; };
    const auto volume = [](const Point& a, const Point& b, const Point& c, const Point& d) {
        return dot(b - a, cross(c - a, d - a));
    };
    const Point a = corner(0), b = corner(1), c = corner(2), d = corner(3);
    const double all = volume(a, b, c, d);
    return {volume(place, b, c, d) / all, volume(a, place, c, d) / all, volume(a, b, place, d) / all,
            volume(a, b, c, place) / all};
}

/// The element that holds a place, or none. Finding it takes a look at all of them.
struct Inside {
    std::size_t element = 0;
    std::array<double, 4> shares{};
};
std::optional<Inside> element_at(const Run& run, const Point& place) {
    constexpr double rounding = 1e-9;
    for (std::size_t i = 0; i < run.elements().size(); ++i) {
        const auto& tet = run.elements()[i];
        // Most elements lie wholly to one side of the place, which is quick to see.
        const bool beside = [&] {
            for (std::size_t axis = 0; axis < 3; ++axis) {
                const auto at = [&](std::size_t corner) {
                    return run.points()[static_cast<std::size_t>(tet[corner])][axis];
                };
                const auto [low, high] = std::minmax({at(0), at(1), at(2), at(3)});
                const double slack = rounding + rounding * (high - low);
                if (place[axis] < low - slack || place[axis] > high + slack) return true;
            }
            return false;
        }();
        if (beside) continue;
        const auto shares = shares_in(run.points(), tet, place);
        if (std::ranges::all_of(shares, [](double share) { return share >= -rounding; }))
            return Inside{i, shares};
    }
    return std::nullopt;
}

std::optional<std::vector<double>> values_at(const Run& run, const Field& field, const Point& place) {
    const auto inside = element_at(run, place);
    if (!inside) return std::nullopt;
    const std::size_t width = field.info.width;
    std::vector<double> values(width, 0.0);
    for (std::size_t j = 0; j < width; ++j) {
        if (!field.info.on_points) {
            values[j] = field.values[run.cell_of(inside->element) * width + j];
            continue;
        }
        for (std::size_t corner = 0; corner < 4; ++corner) {
            const auto point = static_cast<std::size_t>(run.elements()[inside->element][corner]);
            values[j] += inside->shares[corner] * field.values[point * width + j];
        }
    }
    return values;
}

std::string in_mm(const Point& p) {
    return std::format("{:.2f} mm, {:.2f} mm, {:.2f} mm", 1e3 * p[0], 1e3 * p[1], 1e3 * p[2]);
}

}  // namespace

FoundList find_values(const Run& run, const Field& numbers, const Search& search) {
    std::vector<std::size_t> hits;
    for (std::size_t i = 0; i < numbers.values.size(); ++i) {
        const double value = numbers.values[i];
        if (search.above && !(value > *search.above)) continue;
        if (search.below && !(value < *search.below)) continue;
        hits.push_back(i);
    }
    // Asked only for low values, the lowest come first.
    const bool low_first = search.below && !search.above;
    const auto shown = static_cast<std::ptrdiff_t>(std::min(search.largest, hits.size()));
    std::ranges::partial_sort(hits, hits.begin() + shown, [&](std::size_t a, std::size_t b) {
        return low_first ? numbers.values[a] < numbers.values[b] : numbers.values[a] > numbers.values[b];
    });
    const auto places = run.places(numbers.info.on_points);
    FoundList list{.places = {}, .total = hits.size()};
    for (std::ptrdiff_t i = 0; i < shown; ++i) {
        const auto number = hits[static_cast<std::size_t>(i)];
        list.places.push_back({number, places[number], numbers.values[number]});
    }
    return list;
}

Found extreme(const Run& run, const Field& numbers, bool largest) {
    const auto& all = numbers.values;
    const auto place = largest ? std::ranges::max_element(all) : std::ranges::min_element(all);
    const auto number = static_cast<std::size_t>(place - all.begin());
    return {number, run.places(numbers.info.on_points)[number], *place};
}

Outcome<std::vector<double>> value_at(const Run& run, const Field& field, const Point& place) {
    if (auto values = values_at(run, field, place)) return std::move(*values);
    const auto nearest = *std::ranges::min_element(
        run.points(), {}, [&](const Point& point) { return geometry::length(point - place); });
    return Problem{"E-INPUT", std::format("There is no material at {}", in_mm(place)),
                   std::format("The nearest point of the part is at {}", in_mm(nearest))};
}

std::vector<LineValue> along_line(const Run& run, const Field& field, const Point& from, const Point& to,
                                  std::size_t count) {
    std::vector<LineValue> line(count);
    const double length = geometry::length(to - from);
    for (std::size_t i = 0; i < count; ++i) {
        const double share = count > 1 ? static_cast<double>(i) / static_cast<double>(count - 1) : 0.0;
        line[i].distance_m = share * length;
        line[i].place = from + share * (to - from);
        line[i].values = values_at(run, field, line[i].place);
    }
    return line;
}

Outcome<files::Written> write_csv(const std::filesystem::path& path, const Run& run,
                                  const std::vector<Field>& fields) {
    if (fields.empty()) return Problem{"E-INPUT", "No field was chosen", "Name at least one"};
    const bool on_points = fields.front().info.on_points;
    std::string text =
        std::format("# run {}, {}, places of the shape before it moved\n", run.id(),
                    on_points ? "one row for each point" : "one row for each element, at its centre");
    text += on_points ? "point,x (m),y (m),z (m)" : "element,x (m),y (m),z (m)";
    static const std::map<std::size_t, std::vector<std::string>> parts{
        {3, {"x", "y", "z"}}, {6, {"xx", "yy", "zz", "xy", "yz", "xz"}}};
    for (const auto& field : fields) {
        if (field.info.on_points != on_points) {
            return Problem{
                "E-INPUT",
                std::format("{} and {} do not fit in one table", fields.front().info.name, field.info.name),
                "Write one table for values on points, and one for values on elements"};
        }
        for (std::size_t j = 0; j < field.info.width; ++j) {
            const auto known = parts.find(field.info.width);
            const std::string part = field.info.width == 1  ? ""
                                     : known != parts.end() ? " " + known->second[j]
                                                            : std::format(" {}", j + 1);
            text += std::format(",{}{}{}", field.info.name, part,
                                field.info.unit.empty() ? "" : " (" + field.info.unit + ")");
        }
    }
    text += "\n";
    const auto places = run.places(on_points);
    for (std::size_t i = 0; i < places.size(); ++i) {
        text += std::format("{},{},{},{}", i, places[i][0], places[i][1], places[i][2]);
        for (const auto& field : fields) {
            for (std::size_t j = 0; j < field.info.width; ++j) {
                text += std::format(",{}", field.values[i * field.info.width + j]);
            }
        }
        text += "\n";
    }
    return files::write_safely(path, text);
}

}  // namespace matrix::results
