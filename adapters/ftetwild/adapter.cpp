#include "adapters/ftetwild/adapter.hpp"

#include "adapters/contract/described.hpp"
#include "adapters/ftetwild/run.hpp"

namespace matrix::ftetwild {
namespace {

constexpr const char* kName = "ftetwild";
constexpr const char* kProgram = "FloatTetwild_bin";
constexpr const char* kGet = "pixi run -e tools ftetwild";

class FtetwildMesher : public adapters::Mesher {
  public:
    [[nodiscard]] std::string name() const override { return kName; }
    [[nodiscard]] std::string label() const override { return "fTetWild"; }
    [[nodiscard]] std::string how_to_get() const override { return kGet; }
    [[nodiscard]] Outcome<std::filesystem::path> program() const override {
        return engine::find_tool(kName, kProgram);
    }
    [[nodiscard]] std::vector<geometry::MesherSetting> settings() const override {
        return ftetwild::settings();
    }
    [[nodiscard]] Outcome<geometry::Mesh> mesh(const geometry::Surface& surface,
                                               const geometry::MeshOptions& options) const override {
        return ftetwild::mesh(surface, {.size_m = options.size_m,
                                        .max_move_m = options.max_change_m,
                                        .limit = engine::Seconds(options.limit_s),
                                        .threads = options.cores,
                                        .own = options.own,
                                        .stop = options.stop});
    }
};

}  // namespace

std::shared_ptr<const adapters::Adapter> make_adapter() {
    static const auto one = std::make_shared<const adapters::DescribedTool>(adapters::Description{
        .card = {.name = kName,
                 .does = "makes meshes",
                 .program = kProgram,
                 .get = kGet,
                 .window = {},
                 .needed = true},
        .ask_version = {},
        .ask_options = {"--help"},
        .options = {},
        .functions = {{"mesh",
                       "Fills a surface with four-sided elements. Its own settings and units",
                       {"--input={source}", "--output={target}", "{settings}"}}}});
    return one;
}

std::shared_ptr<const adapters::Mesher> make_mesher() { return std::make_shared<const FtetwildMesher>(); }

}  // namespace matrix::ftetwild
