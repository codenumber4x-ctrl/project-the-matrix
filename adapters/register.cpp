#include "adapters/register.hpp"

#include "adapters/contract/renderer.hpp"
#include "adapters/mitsuba/adapter.hpp"

namespace matrix::adapters {

void add_picture_and_sound_tools() { add_renderer(mitsuba::make_renderer()); }

}  // namespace matrix::adapters
