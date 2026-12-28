#pragma once

#include <functional>
#include <memory>

#include "adapters/contract/job_tool.hpp"
#include "core/commands/command.hpp"
#include "core/pictures/picture.hpp"

namespace matrix::adapters {

/// One thing in a picture: a file with its skin in metres, and how it looks.
struct RenderPart {
    std::string name;
    std::filesystem::path shape;  ///< .ply
    pictures::Look look;
};

/// A picture to make, in our own words and in SI units. Only the fields called `own` are in the words of
/// tools, each under the name of its tool. A renderer reads only its own section.
struct RenderOrder {
    pictures::Setup setup;
    pictures::Stand camera;
    std::vector<RenderPart> parts;
    Json note = Json::object();      ///< to be kept inside the picture, such as its camera
    Json settings = Json::object();  ///< of the tool for the whole project. Those in `own` win
    int cores = 2;
};

/// picture.exr holds the true light, picture.png what an eye would see.
struct MadePicture {
    double seconds = 0.0;
    double mean_light = 0.0;  ///< 1 is white
};

/// Makes a picture of a scene. Its files appear in the folder only when they are whole.
class Renderer : public JobTool {
  public:
    [[nodiscard]] virtual Outcome<std::string> version() const = 0;
    /// Everything in this order that the tool cannot do, or whose `own` settings it does not know. Those that
    /// come as `stops` make a picture impossible, the others are left out of it.
    struct Misfit {
        Problem problem;
        bool stops = false;
    };
    [[nodiscard]] virtual std::vector<Misfit> does_not_fit(
        const pictures::Setup& setup, const std::vector<pictures::Look>& looks) const = 0;
    /// Tells `progress` its share. When that says stop, it ends with an error and leaves no picture.
    [[nodiscard]] virtual Outcome<MadePicture> render(const RenderOrder& order,
                                                      const std::filesystem::path& folder,
                                                      Progress& progress) const = 0;
};

/// The first one added is the standard.
void add_renderer(std::shared_ptr<const Renderer> renderer);
std::vector<std::shared_ptr<const Renderer>> list_renderers();
/// The standard one if the name is empty. E-INPUT names the ones there are.
Outcome<std::shared_ptr<const Renderer>> find_renderer(const std::string& name);

}  // namespace matrix::adapters
