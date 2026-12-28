#pragma once

#include <mutex>

#include "adapters/contract/renderer.hpp"
#include "core/files/atomic_write.hpp"

namespace matrix::tests {

/// A renderer made for tests, to prove that the tool of a picture can be swapped. It writes what it was asked
/// for in place of light, and has no parallel camera.
class PaperRenderer : public adapters::Renderer {
  public:
    [[nodiscard]] std::string name() const override { return "paper"; }
    [[nodiscard]] std::string label() const override { return "Paper"; }
    [[nodiscard]] std::string how_to_get() const override { return {}; }
    [[nodiscard]] Outcome<std::filesystem::path> program() const override { return std::filesystem::path(); }
    [[nodiscard]] Outcome<std::string> version() const override { return std::string("1"); }

    [[nodiscard]] std::vector<Misfit> does_not_fit(const pictures::Setup& setup,
                                                   const std::vector<pictures::Look>&) const override {
        std::vector<Misfit> found;
        if (setup.camera.kind == "parallel") {
            found.push_back(
                {{"E-INPUT", "Paper has no parallel camera", "Use perspective, or another renderer"}, true});
        }
        return found;
    }

    [[nodiscard]] Outcome<adapters::MadePicture> render(const adapters::RenderOrder& order,
                                                        const std::filesystem::path& folder,
                                                        Progress& progress) const override {
        Json words{{"place", order.camera.place},
                   {"look_at", order.camera.look_at},
                   {"rays", order.setup.rays},
                   {"note", order.note},
                   {"parts", Json::array()}};
        for (const auto& part : order.parts) {
            words["parts"].push_back({{"name", part.name},
                                      {"colour", part.look.colour},
                                      {"bytes", std::filesystem::file_size(part.shape)}});
        }
        for (const auto* name : {"picture.png", "picture.exr"}) {
            if (const auto done = files::write_safely(folder / name, words.dump()); !done)
                return done.problem();
            if (progress.tell) progress.tell(0.5, name);
            if (progress.stop) return Problem{"E-TOOL", "Stopped", "Render again"};
        }
        return adapters::MadePicture{.seconds = 0.0, .mean_light = 1.0};
    }
};

inline void add_paper_renderer() {
    static std::once_flag done;
    std::call_once(done, [] { adapters::add_renderer(std::make_shared<const PaperRenderer>()); });
}

}  // namespace matrix::tests
