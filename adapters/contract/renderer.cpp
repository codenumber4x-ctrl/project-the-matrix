#include "adapters/contract/renderer.hpp"

#include "adapters/contract/tool_list.hpp"

namespace matrix::adapters {
namespace {

ToolList<Renderer>& table() {
    static ToolList<Renderer> list("renderer");
    return list;
}

}  // namespace

void add_renderer(std::shared_ptr<const Renderer> renderer) { table().add(std::move(renderer)); }
std::vector<std::shared_ptr<const Renderer>> list_renderers() { return table().all(); }
Outcome<std::shared_ptr<const Renderer>> find_renderer(const std::string& name) { return table().find(name); }

}  // namespace matrix::adapters
