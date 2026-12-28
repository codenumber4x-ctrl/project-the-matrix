#include "adapters/contract/renderer.hpp"

#include "adapters/contract/known.hpp"

namespace matrix::adapters {
namespace {

Known<Renderer>& renderers() {
    static Known<Renderer> all;
    return all;
}

}  // namespace

void add_renderer(std::shared_ptr<const Renderer> renderer) { renderers().push_back(std::move(renderer)); }
std::vector<std::shared_ptr<const Renderer>> list_renderers() { return renderers(); }
Outcome<std::shared_ptr<const Renderer>> find_renderer(const std::string& name) {
    return find_known(renderers(), name, "renderer");
}

}  // namespace matrix::adapters
