#pragma once

#include <filesystem>

#include "adapters/contract/renderer.hpp"
#include "core/commands/session.hpp"

/// From a camera of the project, and perhaps a run, to everything that a renderer needs.
namespace matrix::commands {

struct PictureWish {
    pictures::Setup setup;
    std::optional<Item> run;       ///< its result, in place of the shapes of the parts
    std::filesystem::path result;  ///< the file of that result
    std::optional<double> time_s;  ///< of one picture. The last moment if left out
    bool series = false;
};

/// Writes the shapes for the renderer into `folder`.
Outcome<adapters::RenderOrder> make_order(const Session& session, const PictureWish& wish,
                                          const std::filesystem::path& folder, Progress& progress);

/// The look of each part that is shown, in the same order. Colours of a run count for the part of its study.
struct ShownPart {
    Item part;
    std::string look_name;
    pictures::Look look;
};
Outcome<std::vector<ShownPart>> shown_parts(const Session& session, const PictureWish& wish);

/// The file of a finished run that holds most moments.
Outcome<std::filesystem::path> result_file(const std::filesystem::path& run);

}  // namespace matrix::commands
