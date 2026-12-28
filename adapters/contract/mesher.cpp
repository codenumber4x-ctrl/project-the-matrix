#include "adapters/contract/mesher.hpp"

#include "adapters/contract/known.hpp"
#include "core/validation/schema.hpp"

namespace matrix::adapters {
namespace {

Known<Mesher>& meshers() {
    static Known<Mesher> all;
    return all;
}

}  // namespace

void add_mesher(std::shared_ptr<const Mesher> mesher) {
    validation::offer_tool(validation::ToolJob::kMesher, mesher->name());
    // The core meshes parts through a table of its own, because it knows no outside tool.
    geometry::add_mesher({mesher->name(), mesher->label(), mesher->settings(),
                          [mesher](const geometry::Surface& surface, const geometry::MeshOptions& options) {
                              return mesher->mesh(surface, options);
                          }});
    meshers().push_back(std::move(mesher));
}

std::vector<std::shared_ptr<const Mesher>> list_meshers() { return meshers(); }

Outcome<std::shared_ptr<const Mesher>> find_mesher(const std::string& name) {
    return find_known(meshers(), name, "mesher");
}

}  // namespace matrix::adapters
