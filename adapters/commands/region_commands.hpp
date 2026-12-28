#pragma once

#include <vector>

#include "core/commands/session.hpp"
#include "core/geometry/selection/region.hpp"

namespace matrix {

/// NameRegion and MeasureRegion.
void add_region_commands();

namespace commands {

/// What a region of this part is chosen from: its newest mesh that fits, or its shape without one.
Outcome<geometry::Selectable> shape_to_select(const Session& session, const Item& part);
Outcome<geometry::NamedRegion> region_of(const Session& session, const Item& region);

/// Rules as a person writes them, with units, such as {by: ball, place: [1 mm, 0, 0], distance: 2 mm}. A
/// slice may be given as shares of the length of the part, such as {by: along, share: [0, 0.1]}.
/// Without a direction, that is the longest one of `outline`, the shape before it was meshed.
Outcome<std::vector<geometry::SelectRule>> rules_of(const Json& rules, const geometry::Selectable& shape,
                                                    const std::vector<geometry::Point>& outline);

/// Regions of the part that this mesh does not hold any more, or only a piece of.
std::vector<Problem> lost_regions(const Session& session, const Item& mesh);

}  // namespace commands
}  // namespace matrix
