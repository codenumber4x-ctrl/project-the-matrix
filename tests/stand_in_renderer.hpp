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
    [[nodiscard]] Outcome<std::filesystem::path> program() const override { return std::filesystem::path(); }
    [[nodiscard]] Outcome<std::string> version() const override { return std::string("1"); }

    [[nodiscard]] std::vector<Misfit> does_not_fit(const pictures::Setup& setup,
                                                   const std::vector<pictures::Look>&) const override {
        std::vector<Misfit> found;
        if (setup.camera.kind == "parallel") {
            found.push_back(
                {{"E-INPUT", "Paper has no parallel camera", "Use perspective, or another renderer"}, true});
        }
        if (setup.remove_noise)
            found.push_back({{"NOTE", "Paper cannot remove noise", "Nothing to do"}, false});
        return found;
    }

    [[nodiscard]] Outcome<std::vector<adapters::MadePicture>> render(const adapters::RenderOrder& order,
                                                                     const std::filesystem::path& folder,
                                                                     Progress& progress) const override {
        std::vector<adapters::MadePicture> made;
        for (const auto& moment : order.moments) {
            if (progress.stop) break;
            Json words{{"place", moment.camera.place},
                       {"look_at", moment.camera.look_at},
                       {"rays", order.setup.rays},
                       {"note", order.note},
                       {"parts", Json::array()}};
            for (const auto& part : moment.parts) {
                words["parts"].push_back({{"name", part.name},
                                          {"colour", part.look.colour},
                                          {"coloured", part.coloured_points},
                                          {"bytes", std::filesystem::file_size(part.shape)}});
            }
            for (const auto* ending : {".png", ".exr"}) {
                if (const auto done = files::write_safely(folder / (moment.name + ending), words.dump());
                    !done)
                    return done.problem();
            }
            made.push_back({moment.name, moment.time_s, 0.0, 1.0});
            if (progress.tell)
                progress.tell(static_cast<double>(made.size()) / static_cast<double>(order.moments.size()),
                              moment.name);
        }
        return made;
    }
};

inline void add_paper_renderer() {
    static std::once_flag done;
    std::call_once(done, [] { adapters::add_renderer(std::make_shared<const PaperRenderer>()); });
}

}  // namespace matrix::tests
