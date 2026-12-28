#include <map>

#include "core/geometry/formats/formats.hpp"

namespace matrix::geometry::formats {

std::vector<Family> families(const Mesh& mesh, std::size_t count,
                             const std::vector<std::int32_t> Region::* choose) {
    std::vector<std::vector<std::size_t>> regions(count);
    for (std::size_t r = 0; r < mesh.regions.size(); ++r) {
        for (const auto member : mesh.regions[r].*choose)
            regions[static_cast<std::size_t>(member)].push_back(r);
    }
    std::map<std::vector<std::size_t>, std::vector<std::size_t>> members;
    for (std::size_t i = 0; i < count; ++i) members[regions[i]].push_back(i);
    std::vector<Family> list;
    for (auto& [in, of] : members) list.push_back({in, std::move(of)});
    return list;
}

}  // namespace matrix::geometry::formats
