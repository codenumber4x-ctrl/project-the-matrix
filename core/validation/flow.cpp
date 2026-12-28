#include "core/validation/flow.hpp"

namespace matrix::validation {

Outcome<Box> FlowSpace::around(const Box& parts) const {
    Box space = parts;
    const double sign = inside ? -1.0 : 1.0;
    if (size_of_box_m) {
        space = {{}, *size_of_box_m};
    } else {
        space.low[axis] -= sign * (backwards ? behind_m : before_m);
        space.high[axis] += sign * (backwards ? before_m : behind_m);
        for (std::size_t other = 0; other < 3; ++other) {
            if (other == axis) continue;
            const double free = inside ? 1.5 * size_m : beside_m;  // the part itself ends the space there
            space.low[other] -= free;
            space.high[other] += free;
        }
    }
    for (std::size_t each = 0; each < 3; ++each) {
        if (space.high[each] - space.low[each] >= 2.0 * size_m) continue;
        return Problem{"E-SHAPE", "The space for the fluid is thinner than two cells",
                       "Make the space larger, or the cells smaller"};
    }
    return space;
}

}  // namespace matrix::validation
