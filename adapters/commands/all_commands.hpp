#pragma once

namespace matrix {

/// Makes every command known. The window, the command line, and Python call it once at their start. Calling
/// it again does nothing.
void add_all_commands();

}  // namespace matrix
