#pragma once

#include "adapters/ftetwild/run.hpp"
#include "tests/anatomy.hpp"

namespace matrix::tests {

/// A solid mesh of a real part, made by fTetWild. Fails if fTetWild is not installed.
inline geometry::Mesh mesh_of(const geometry::Surface& surface, double size_mm, double max_move_mm) {
    auto mesh = ftetwild::mesh(surface, {.size_m = size_mm * 1e-3, .max_move_m = max_move_mm * 1e-3});
    if (!mesh) FAIL(mesh.problem().code << ": " << mesh.problem().text << ". " << mesh.problem().fix);
    return std::move(mesh.value());
}

}  // namespace matrix::tests
