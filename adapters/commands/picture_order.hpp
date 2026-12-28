#pragma once

#include <filesystem>

#include "adapters/contract/renderer.hpp"
#include "core/commands/session.hpp"

/// From a camera of the project to everything that a renderer needs.
namespace matrix::commands {

/// Writes the shapes for the renderer into `folder`.
Outcome<adapters::RenderOrder> make_order(const Session& session, const pictures::Setup& setup,
                                          const std::filesystem::path& folder);

/// The look of each part that is shown, in the same order.
struct ShownPart {
    Item part;
    std::string look_name;
    pictures::Look look;
};
Outcome<std::vector<ShownPart>> shown_parts(const Session& session, const pictures::Setup& setup);

}  // namespace matrix::commands
