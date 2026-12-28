#pragma once

#include <memory>

#include "adapters/contract/job_tool.hpp"
#include "core/geometry/mesh/make.hpp"

namespace matrix::adapters {

/// Fills a surface with four-sided elements. The core then checks each mesh and tries again if it fell into
/// pieces, see core/geometry/mesh/make.hpp, so an adapter only starts its tool.
class Mesher : public JobTool {
  public:
    /// Of the tool itself, by its own names, for forms and help. Users give them as MeshOptions::own.
    [[nodiscard]] virtual std::vector<geometry::MesherSetting> settings() const = 0;
    /// Everything in metres. `options` always has a size and a largest change above zero.
    [[nodiscard]] virtual Outcome<geometry::Mesh> mesh(const geometry::Surface& surface,
                                                       const geometry::MeshOptions& options) const = 0;
};

/// The first one added is the standard.
void add_mesher(std::shared_ptr<const Mesher> mesher);
std::vector<std::shared_ptr<const Mesher>> list_meshers();
/// The standard one if the name is empty. E-INPUT names the ones there are.
Outcome<std::shared_ptr<const Mesher>> find_mesher(const std::string& name);

}  // namespace matrix::adapters
