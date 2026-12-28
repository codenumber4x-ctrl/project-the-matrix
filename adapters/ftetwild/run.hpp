#pragma once

#include "core/geometry/mesh/make.hpp"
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
    std::map<std::string, std::string> own{};  ///< its other settings, by its own names, see settings()
    const std::atomic<bool>* stop = nullptr;
};

/// Fills a surface with four-sided elements. Holes and crossings are allowed.
Outcome<geometry::Mesh> mesh(const geometry::Surface& surface, const Options& options);

/// Every setting that it has, except those that Options gives.
const std::vector<geometry::MesherSetting>& settings();

}  // namespace matrix::ftetwild
