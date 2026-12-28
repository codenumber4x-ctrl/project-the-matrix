#pragma once

#include <array>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#include "core/commands/command.hpp"
#include "core/files/atomic_write.hpp"
#include "core/geometry/shapes.hpp"

/// Reads finished runs, without ParaView. All values are in SI units. Places are those of the shape before it
/// moved, and points and elements are numbered from 0.
namespace matrix::results {

using geometry::Point;

struct FieldInfo {
    std::string name;  ///< such as stress
    std::string unit;  ///< such as Pa, or empty
    bool on_points = true;
    std::size_t width = 1;  ///< numbers for each point or element
    std::size_t count = 0;

    [[nodiscard]] std::string full_name() const { return unit.empty() ? name : name + " (" + unit + ")"; }
};

struct Field {
    FieldInfo info;
    std::vector<double> values;  ///< row after row
};

/// A run folder, or a single .vtu file of ours.
class Run {
  public:
    static Outcome<Run> open(const std::filesystem::path& path);

    [[nodiscard]] const std::filesystem::path& folder() const { return folder_; }
    [[nodiscard]] const std::filesystem::path& file() const { return file_; }
    [[nodiscard]] std::string id() const;                           ///< the name of its folder
    [[nodiscard]] const Json& summary() const { return summary_; }  ///< empty for a single file
    [[nodiscard]] const std::vector<Point>& points() const { return points_; }
    /// Four-sided elements. Cells with eight corners are cut into six of them.
    [[nodiscard]] const std::vector<geometry::Tet>& elements() const { return elements_; }
    /// As the solver used them. Values belong to these.
    [[nodiscard]] std::size_t cells() const { return elements_.size() / pieces_; }
    [[nodiscard]] std::size_t cell_of(std::size_t element) const { return element / pieces_; }
    [[nodiscard]] const std::vector<FieldInfo>& fields() const { return infos_; }

    /// With or without the unit in its name. E-NOTFOUND says which name was probably meant.
    [[nodiscard]] Outcome<Field> field(const std::string& name) const;
    /// The place of each point, or the centre of each element.
    [[nodiscard]] std::vector<Point> places(bool of_points) const;

  private:
    std::filesystem::path folder_, file_;
    Json summary_ = Json::object();
    std::string data_;  ///< the file
    std::vector<Point> points_;
    std::vector<geometry::Tet> elements_;
    std::size_t pieces_ = 1;  ///< elements for each cell
    std::vector<FieldInfo> infos_;
    std::vector<std::size_t> starts_;  ///< of the numbers of each field, in data_
};

/// One number for each row. `part` is x, y, z, or size of three numbers, and xx, yy, zz, xy, yz, or xz of a
/// stress. Without it, three numbers give their size, and a stress is refused.
Outcome<Field> one_part(const Field& field, const std::string& part);

struct Found {
    std::size_t number = 0;
    Point place{};
    double value = 0.0;
};

/// Places whose value is above or below a limit, from the most extreme on, at most `largest` of them. `total`
/// counts all.
struct Search {
    std::optional<double> above, below;
    std::size_t largest = 10;
};
struct FoundList {
    std::vector<Found> places;
    std::size_t total = 0;
};
FoundList find_values(const Run& run, const Field& numbers, const Search& search);

/// The smallest or largest value.
Found extreme(const Run& run, const Field& numbers, bool largest);

/// All numbers of the field at one place. Between points it is interpolated within the element. E-INPUT if
/// the place lies outside of the part, with the nearest point.
Outcome<std::vector<double>> value_at(const Run& run, const Field& field, const Point& place);

/// Values at evenly spaced places on a straight line. Outside of the part there is none.
struct LineValue {
    double distance_m = 0.0;
    Point place{};
    std::optional<std::vector<double>> values;
};
std::vector<LineValue> along_line(const Run& run, const Field& field, const Point& from, const Point& to,
                                  std::size_t count);

/// A table with places, units in its heads, and the ID of the run in its first line.
Outcome<files::Written> write_csv(const std::filesystem::path& path, const Run& run,
                                  const std::vector<Field>& fields);

}  // namespace matrix::results
