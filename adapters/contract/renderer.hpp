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
    bool coloured_points =
        false;  ///< the file has a colour at each point, which counts in place of the look's
};

struct RenderMoment {
    std::string name;  ///< of the files, without ending
    std::optional<double> time_s;
    pictures::Stand camera;
    std::vector<RenderPart> parts;
};

/// Pictures to make, in our own words and in SI units. Only the fields called `own` are in the words of
/// tools, each under the name of its tool. A renderer reads only its own section.
struct RenderOrder {
    pictures::Setup setup;
    std::vector<RenderMoment> moments;
    Json note = Json::object();      ///< to be kept inside each picture, such as the run
    Json settings = Json::object();  ///< of the tool for the whole project. Those in `own` win
    int cores = 2;
};

struct MadePicture {
    std::string name;  ///< NAME.exr holds the true light, NAME.png what an eye would see
    std::optional<double> time_s;
    double seconds = 0.0;
    double mean_light = 0.0;  ///< 1 is white
};

/// Makes pictures of a scene. Each picture appears in the folder only when it is whole, so a stopped series
/// keeps the finished ones.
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
    /// Tells `progress` the share of all pictures, and ends when it says stop. Then the answer holds the
    /// pictures that were finished.
    [[nodiscard]] virtual Outcome<std::vector<MadePicture>> render(const RenderOrder& order,
                                                                   const std::filesystem::path& folder,
                                                                   Progress& progress) const = 0;
};

/// The first one added is the standard.
void add_renderer(std::shared_ptr<const Renderer> renderer);
std::vector<std::shared_ptr<const Renderer>> list_renderers();
/// The standard one if the name is empty. E-NOTFOUND names the ones there are.
Outcome<std::shared_ptr<const Renderer>> find_renderer(const std::string& name);

}  // namespace matrix::adapters
