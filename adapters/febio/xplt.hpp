#pragma once

#include <array>
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

#include "core/errors/outcome.hpp"

namespace matrix::febio {

/// What FEBio wrote into its plot file. Numbers of points and elements are places, from 0.
struct Xplt {
    enum class Where { kPoints, kDomains, kSurfaces };
    enum class Storage { kNode, kItem, kCorner, kRegion };
    struct Variable {
        std::string name;
        Where where = Where::kPoints;
        Storage storage = Storage::kItem;
        std::size_t width = 1;
        std::vector<std::string> parts{};  ///< names of the entries of a list, such as solutes
    };
    struct Domain {
        std::string name;
        int type = 0;                                     ///< FEBio's number of the shape
        std::vector<std::int32_t> ids;                    ///< of the elements, from 1
        std::vector<std::vector<std::int32_t>> elements;  ///< their points
    };
    struct SurfaceFaces {
        std::string name;
        std::size_t corners = 0;  ///< the most that a face here has
        std::vector<std::vector<std::int32_t>> faces;
    };
    /// Numbers of one variable in one domain or surface.
    struct Block {
        std::size_t variable = 0;
        std::size_t region = 0;  ///< which domain or surface, from 0
        std::vector<float> values;
    };
    struct Moment {
        double time_s = 0.0;
        std::vector<Block> blocks;
    };
    std::vector<std::array<double, 3>> points;
    std::vector<Domain> domains;
    std::vector<SurfaceFaces> surfaces;
    std::vector<Variable> variables;
    std::vector<Moment> moments;
};

/// E-RESULT if the file is damaged. A last moment that is cut is left out, because a run may have been
/// stopped while it was written.
Outcome<Xplt> read_xplt(const std::filesystem::path& path);

}  // namespace matrix::febio
