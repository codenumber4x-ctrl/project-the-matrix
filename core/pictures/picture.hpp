#pragma once

#include <optional>
#include <string>
#include <vector>

#include "core/geometry/shapes.hpp"
#include "core/validation/schema.hpp"

/// What a picture shows, in our own words. A picture is taken by a camera of the project: one file that holds
/// its place and lens, the lights, the look of each part, and how good the picture must be. No tool is named
/// here. Only `own` holds settings of tools, each under the name of its tool.
namespace matrix::pictures {

using geometry::Point;

/// How a surface looks. The words are those of the "principled" model that most renderers share.
struct Look {
    std::array<double, 3> colour{0.7, 0.7, 0.7};  ///< shares of red, green, and blue that come back
    double roughness = 0.5;                       ///< 0 is a mirror, 1 is chalk
    double metal = 0.0;                           ///< 1 for a metal
    double clear = 0.0;                           ///< 1 for glass
    double refraction = 1.5;                      ///< how strongly it bends light
    double coat = 0.0;                            ///< a clear, wet layer on top
    Json own = Json::object();
};

struct Camera {
    std::string kind = "perspective";
    std::string view = "front";  ///< from where, if there is no place
    std::optional<Point> place, look_at;
    Point up{0, 0, 1};
    double focal_length_m = 0.05, film_width_m = 0.036;
    double f_number = 0.0;  ///< 0: everything is sharp
    double focus_m = 0.0;   ///< distance that is sharp. 0: that of look_at
    double height_m = 0.0;  ///< seen by a parallel camera. 0: all of the parts
    struct Stop {
        double time_s;
        Point place, look_at;
    };
    std::vector<Stop> path;  ///< a movement of the camera over time
    Json own = Json::object();
};

struct Light {
    std::string kind;       ///< sky, sun, point, area, or surroundings
    double strength = 1.0;  ///< 1 lights a white surface so that it is white in the picture
    std::array<double, 3> colour{1, 1, 1};
    Point from{0, 0, 1};  ///< direction to the sun
    std::optional<Point> place, look_at;
    double size_m = 0.0;  ///< side of an area lamp
    std::string file;     ///< picture of the surroundings
    Json own = Json::object();
};

struct PartLook {
    std::string part, look;
};

/// Colours that show a value of a result.
struct ValueColours {
    std::string value, part, colours = "viridis";
    std::optional<std::array<double, 2>> limits;
    double moved = 1.0;  ///< the movement is shown this many times
};

struct Series {
    std::optional<double> from_s, to_s;
    double every_s = 0.0;  ///< 0: at each saved moment
    int each = 1;          ///< only each second, third, ... saved moment
};

struct Setup {
    std::string name, renderer;  ///< the standard renderer if empty
    Camera camera;
    std::vector<Light> lights;
    std::vector<PartLook> parts;  ///< all parts of the project if empty
    ValueColours value;
    Series series;
    int width = 1280, height = 720, rays = 64, bounces = 8, seed = 0;
    double exposure = 0.0;  ///< in stops, only for the .png
    bool remove_noise = false;
    Json own = Json::object();
};

const validation::Field& setup_fields();
/// `name` is for messages.
Outcome<Setup> read_setup(const std::string& text, const std::string& name);
/// A camera that can take a picture at once.
std::string new_setup(const std::string& name, const std::string& view);

/// Looks that come with the program. They are chosen for the eye, not measured.
std::vector<std::string> look_names();
/// A look of the library, or the field `optical` of a material.
Outcome<Look> find_look(const std::string& name);
Outcome<Look> read_look(const Json& optical, const std::string& name);

/// The two corners of everything that is shown.
struct Extent {
    Point low{}, high{};
    [[nodiscard]] Point middle() const { return 0.5 * (low + high); }
    [[nodiscard]] double radius() const { return 0.5 * geometry::length(high - low); }
};
/// Where the camera stands and looks at this time. Without a place of its own it sees everything.
struct Stand {
    Point place, look_at, up;
    double height_m;
};
Stand stand_of(const Setup& setup, const Extent& extent, double time_s);

/// Moments to show, out of those that were saved. A camera path without a result gives its own moments.
Outcome<std::vector<double>> moments_of(const Setup& setup, const std::vector<double>& saved);

}  // namespace matrix::pictures
