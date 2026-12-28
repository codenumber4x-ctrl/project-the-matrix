// The plot file of FEBio as fields for each moment, whatever variables a study asks for.
#include <algorithm>
#include <cmath>
#include <format>
#include <map>
#include <set>

#include "adapters/febio/setup.hpp"
#include "adapters/febio/xplt.hpp"

namespace matrix::febio {
namespace {

using adapters::SolverResults;
using geometry::Field;
using validation::Setup;

/// Averages of what several elements or faces say about one point.
class Mean {
  public:
    Mean(std::size_t rows, std::size_t width) : sums_(rows * width), counts_(rows), width_(width) {}
    void add(std::size_t row, const float* values) {
        for (std::size_t i = 0; i < width_; ++i) sums_[row * width_ + i] += values[i];
        ++counts_[row];
    }
    std::vector<double> take() {
        for (std::size_t row = 0; row < counts_.size(); ++row) {
            if (counts_[row] < 2) continue;
            for (std::size_t i = 0; i < width_; ++i) sums_[row * width_ + i] /= counts_[row];
        }
        return std::move(sums_);
    }

  private:
    std::vector<double> sums_;
    std::vector<int> counts_;
    std::size_t width_;
};

class Fields {
  public:
    Fields(const Xplt& plot, const adapters::Catalogue& catalogue) : plot_(plot), catalogue_(catalogue) {
        for (const auto& domain : plot.domains) {
            if (is_solid(domain)) elements_ += domain.elements.size();
        }
    }

    std::vector<Field> at(const Xplt::Moment& moment) const {
        std::vector<Field> fields;
        for (std::size_t i = 0; i < plot_.variables.size(); ++i) {
            const auto& about = plot_.variables[i];
            if (about.width == 0) continue;
            // A value of domains stands in elements, unless FEBio gives it at their points.
            const bool on_points =
                about.where != Xplt::Where::kDomains || about.storage == Xplt::Storage::kNode;
            Mean mean(on_points ? plot_.points.size() : elements_, about.width);
            bool any = false;
            for (const auto& block : moment.blocks) {
                if (block.variable != i) continue;
                any = true;
                if (about.where == Xplt::Where::kPoints) add_points(mean, about, block);
                if (about.where == Xplt::Where::kDomains) add_domain(mean, about, block);
                if (about.where == Xplt::Where::kSurfaces) add_surface(mean, about, block);
            }
            if (any) split(fields, {name_of(about.name), on_points, about.width, mean.take()}, about);
        }
        return fields;
    }

  private:
    using Block = Xplt::Block;

    /// Springs are a domain too, of lines.
    static bool is_solid(const Xplt::Domain& domain) {
        return !domain.elements.empty() && domain.elements.front().size() > 2;
    }

    static void add_points(Mean& mean, const Xplt::Variable& about, const Block& block) {
        for (std::size_t i = 0; (i + 1) * about.width <= block.values.size(); ++i) {
            mean.add(i, &block.values[i * about.width]);
        }
    }

    /// FEBio numbers the points of a domain in the order in which its elements name them first.
    static std::vector<std::size_t> points_of(const std::vector<std::vector<std::int32_t>>& pieces) {
        std::vector<std::size_t> all;
        std::set<std::int32_t> seen;
        for (const auto& piece : pieces) {
            for (const auto point : piece) {
                if (seen.insert(point).second) all.push_back(static_cast<std::size_t>(point));
            }
        }
        return all;
    }

    void add_domain(Mean& mean, const Xplt::Variable& about, const Block& block) const {
        if (!is_solid(plot_.domains.at(block.region))) return;
        std::size_t first = 0;
        for (std::size_t i = 0; i < block.region; ++i) {
            if (is_solid(plot_.domains[i])) first += plot_.domains[i].elements.size();
        }
        const auto& elements = plot_.domains.at(block.region).elements;
        add_pieces(mean, about, block, elements, 0,
                   [&](std::size_t piece, std::size_t) { return first + piece; });
    }

    void add_surface(Mean& mean, const Xplt::Variable& about, const Block& block) const {
        const auto& surface = plot_.surfaces.at(block.region);
        add_pieces(mean, about, block, surface.faces, surface.corners,
                   [&](std::size_t piece, std::size_t corner) {
                       return static_cast<std::size_t>(surface.faces[piece][corner]);
                   });
    }

    /// `most` is the number of corners for which the file keeps room in each face. 0: as many as there are.
    template <class Row>
    static void add_pieces(Mean& mean, const Xplt::Variable& about, const Block& block,
                           const std::vector<std::vector<std::int32_t>>& pieces, std::size_t most, Row row) {
        const auto value_at = [&](std::size_t place) -> const float* {
            return (place + 1) * about.width <= block.values.size() ? &block.values[place * about.width]
                                                                    : nullptr;
        };
        if (about.storage == Xplt::Storage::kNode) {
            const auto points = points_of(pieces);
            for (std::size_t i = 0; i < points.size(); ++i) {
                if (const auto* value = value_at(i)) mean.add(points[i], value);
            }
            return;
        }
        std::size_t place = 0;
        for (std::size_t piece = 0; piece < pieces.size(); ++piece) {
            const auto corners = pieces[piece].size();
            for (std::size_t corner = 0; corner < corners; ++corner) {
                const auto here = about.storage == Xplt::Storage::kItem     ? piece
                                  : about.storage == Xplt::Storage::kRegion ? 0
                                                                            : place + corner;
                if (const auto* value = value_at(here)) mean.add(row(piece, corner), value);
            }
            place += most > 0 ? most : corners;
        }
    }

    /// Our name if we have one, else FEBio's, with the unit if its list has one.
    [[nodiscard]] std::string name_of(const std::string& febio) const {
        for (const auto& one : plot_names()) {
            if (febio == one.febio) return one.field;
        }
        for (const auto& one : catalogue_.features) {
            if (one["kind"] == "plot data" && one["name"] == febio && one.contains("unit") &&
                one["unit"].is_string()) {
                return std::format("{} ({})", febio, one["unit"].get<std::string>());
            }
        }
        return febio;
    }

    /// One field for each entry of a list, such as each solute.
    static void split(std::vector<Field>& fields, Field field, const Xplt::Variable& about) {
        if (about.parts.size() < 2 || about.width % about.parts.size() != 0) {
            fields.push_back(std::move(field));
            return;
        }
        const auto each = about.width / about.parts.size();
        for (std::size_t part = 0; part < about.parts.size(); ++part) {
            Field one{about.parts[part] + " " + field.name, field.on_points, each, {}};
            for (std::size_t row = part * each; row < field.values.size(); row += about.width) {
                one.values.insert(one.values.end(), field.values.begin() + static_cast<long>(row),
                                  field.values.begin() + static_cast<long>(row + each));
            }
            fields.push_back(std::move(one));
        }
    }

    const Xplt& plot_;
    const adapters::Catalogue& catalogue_;
    std::size_t elements_ = 0;
};

/// FEBio writes the force of the solid on its holder, and the inner force at free points. Ours is the force
/// of the holder on the solid, and zero at free points. A load on a held point is not in FEBio's number.
void set_reaction(Field& force, const adapters::SolverStep& step, double time_s) {
    const auto& setup = *step.study.setup;
    const auto now = setup.step_at(time_s);
    std::vector<char> held(step.mesh.points.size(), 0);
    const auto each = [&](auto action) {
        for (const auto& one : setup.conditions) action(one, std::size_t{0});
        for (const auto& one : setup.steps[now].conditions) action(one, now);
    };
    each([&](const validation::SetupCondition& one, std::size_t) {
        const auto own = one.tools.find(step.study.solver);
        const bool holds = one.kind == "hold" || one.kind == "move" ||
                           (own != one.tools.end() && one.kind == "feature" &&
                            own->value("feature", "").starts_with("boundary condition"));
        if (!holds) return;
        for (const auto& where : one.where) {
            for (const auto point : step.parts->places.at(where).points)
                held[static_cast<std::size_t>(point)] = 1;
        }
    });
    for (std::size_t i = 0; i < force.values.size(); ++i) {
        force.values[i] = held[i / 3] != 0 ? -force.values[i] : 0.0;
    }
    each([&](const validation::SetupCondition& one, std::size_t first) {
        if (one.kind != "load") return;
        const double share = setup.share_at(one, first, time_s);
        for (const auto& where : one.where) {
            const auto& points = step.parts->places.at(where).points;
            for (const auto point : points) {
                const auto i = static_cast<std::size_t>(point);
                for (std::size_t axis = 0; axis < 3 && held[i] != 0; ++axis) {
                    force.values[3 * i + axis] -=
                        share * one.value[axis] / static_cast<double>(points.size());
                }
            }
        }
    });
}

bool close(double a, double b, double end) { return std::abs(a - b) <= 1e-6 * end; }

}  // namespace

Outcome<SolverResults> read_setup(const adapters::SolverStep& step, const adapters::Catalogue& catalogue,
                                  const std::filesystem::path& folder, bool all) {
    const auto plot = read_xplt(folder / kPlotFile);
    if (!plot) return plot.problem();
    const auto& setup = *step.study.setup;
    const double end = setup.end_s();
    if (plot.value().points.size() != step.mesh.points.size()) {
        return Problem{"E-RESULT", "The plot file of FEBio has another mesh", "Run it again"};
    }
    const auto wanted = setup.wanted_times();
    const Fields fields(plot.value(), catalogue);
    SolverResults results;
    results.rounding_N = rounding_of(step);
    for (const auto& moment : plot.value().moments) {
        // FEBio always adds the start, and its times are short numbers. Ours are exact.
        const auto asked =
            std::ranges::find_if(wanted, [&](double t) { return close(t, moment.time_s, end); });
        if (asked == wanted.end() && (!wanted.empty() || moment.time_s <= 0.0)) continue;
        const double time_s = asked != wanted.end() ? *asked
                              : close(moment.time_s, end, end)
                                  ? end
                                  : std::stod(std::format("{:.7g}", moment.time_s));
        auto list = fields.at(moment);
        for (auto& field : list) {
            if (field.name == adapters::field_names::kReaction) set_reaction(field, step, time_s);
        }
        results.moments.push_back({time_s, std::move(list)});
    }
    if (!all) return results;
    if (results.moments.empty() || !close(results.moments.back().time_s, end, end)) {
        return Problem{
            "E-CONVERGE",
            std::format("FEBio stopped at {:.0f} % of the run",
                        results.moments.empty() ? 0.0 : 100.0 * results.moments.back().time_s / end),
            "Use more steps, or a smaller load"};
    }
    if (!wanted.empty() && results.moments.size() != wanted.size()) {
        return Problem{"E-RESULT",
                       std::format("FEBio saved {} of the {} times that were asked for",
                                   results.moments.size(), wanted.size()),
                       "Use more steps, or fewer times to save"};
    }
    return results;
}

}  // namespace matrix::febio
