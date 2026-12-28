#pragma once

#include <array>
#include <memory>
#include <optional>
#include <string>

#include "adapters/contract/adapter.hpp"

/// ParaView without its window. Each call starts it, which takes one or two seconds.
namespace matrix::paraview {

std::shared_ptr<const adapters::Adapter> make_adapter();

struct Picture {
    std::string source;        ///< any file that ParaView reads
    std::string target;        ///< .png, .jpg, .tiff, .bmp
    std::string field;         ///< with or without its unit. Empty: the shape alone
    std::string part;          ///< X, Y, or Z of three numbers, XX to XZ of a stress
    Json direction = "front";  ///< front, back, left, right, above, below, corner, or three numbers
    std::array<int, 2> size{1600, 1000};
    bool dark = false;
    std::string colours =
        "viridis";  ///< even ones: viridis, inferno, grey, two sided. Or a name from ParaView
    std::optional<std::array<double, 2>> limits;  ///< of the colours. Else the smallest and largest value
    double moved = 1.0;                           ///< the movement is shown this many times
    std::optional<double> time_s;
    std::string run;                ///< its ID is stored in a .png
    std::string state;              ///< also keep what ParaView did, as a .pvsm file for its own window
    Json display = Json::object();  ///< settings of ParaView's representation, under its own names
    Json view = Json::object();     ///< and of its view
};
Outcome<Result> save_picture(const Picture& picture, Progress& progress);

/// Writes the content of one file to another. The ending of `target` chooses among all writers and exporters
/// of ParaView, and `values` are settings of that writer. `warnings` says what the format could not hold.
Outcome<Result> export_file(const std::string& source, const std::string& target, const Json& values,
                            Progress& progress);

/// The skin of a result at each of these moments, as .ply files in `folder`. No times: the last one.
struct Skins {
    std::string source, folder;
    std::vector<double> times;
    std::string field, part;  ///< a value that gives the colours. Empty: none
    std::string colours = "viridis";
    std::optional<std::array<double, 2>> limits;
    double moved = 1.0;
};
/// {moments: [{time_s, file, low, high}], field, limits, moved}
Outcome<Result> save_skins(const Skins& skins, Progress& progress);

/// Points, elements, size, moments, and fields of a file that ParaView reads.
Outcome<Result> look(const std::string& source, Progress& progress);

}  // namespace matrix::paraview
