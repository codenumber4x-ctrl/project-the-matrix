// Do FEBio and we mean the same element by the same list of points?
#include <catch2/generators/catch_generators.hpp>

#include "core/geometry/mesh/quality.hpp"
#include "core/geometry/mesh/refine.hpp"
#include "core/geometry/repair/find.hpp"
#include "tests/verification/febio_cases.hpp"

using namespace matrix;
using namespace matrix::tests;

// fTetWild is the only mesher and FEBio the only solver that we have yet. ParaView needs the window's tools.
TEST_CASE("part of TST-MESH-102 elements of fTetWild have their exact volume in FEBio",
          "[febio][ftetwild][contract]") {
    const auto& four = GENERATE(false, true) ? coarse_femur() : coarse_biceps();
    const bool ten_points = GENERATE(false, true);
    const auto mesh = ten_points ? geometry::add_middle_points(four) : four;
    const auto results = solved({.mesh = mesh,
                                 .fibres = {},
                                 .material = bone,
                                 .moves = {hold(all_points(mesh))},
                                 .loads = {},
                                 .steps = 1});
    double sum = 0.0, worst = 0.0;
    for (std::size_t n = 0; n < mesh.tets.size(); ++n) {
        CHECK(results.volume_m3[n] > 0.0);
        worst = std::max(worst, std::abs(results.volume_m3[n] / geometry::volume_of(mesh, n) - 1.0));
        sum += results.volume_m3[n];
    }
    // FEBio writes nine digits.
    CHECK(worst < 1e-8);
    // The volume inside the closed skin does not know the elements.
    CHECK(std::abs(sum / geometry::find_problems(geometry::surface_of(mesh)).volume_m3 - 1.0) < 1e-8);
}
