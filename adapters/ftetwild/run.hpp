#pragma once

#include "core/geometry/shapes.hpp"
#include "engine/process/process.hpp"

namespace matrix::ftetwild {

struct Options {
    double size_m = 0.0;  ///< wanted length of element edges
    /// Every place on the new surface lies within this distance of the old one. The other way round
    /// there is no promise: a tip thinner than the elements is cut off, by several mm in a muscle.
    /// geometry::measure_change shows it.
    double max_move_m = 0.0;
    engine::Seconds limit{600};
    int threads = 1;
};

/// Fills a surface with four-sided elements. Holes and crossings are allowed.
Outcome<geometry::Mesh> mesh(const geometry::Surface& surface, const Options& options);

}  // namespace matrix::ftetwild
