#pragma once

#include "core/geometry/import/cad.hpp"

namespace matrix::opencascade {

/// Reads and writes CAD files in the program matrix-geometry. If a file ends that program, this answers
/// E-WORKER, and ours goes on.
geometry::CadTool cad_tool();

}  // namespace matrix::opencascade
