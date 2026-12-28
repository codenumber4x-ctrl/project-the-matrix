#include "engine/study/answer.hpp"

#include <algorithm>
#include <cmath>

namespace matrix::engine {
namespace {

using geometry::Field;
using Stress = std::array<double, 6>;
namespace names = adapters::field_names;

/// The rows of one field, or none if it is not there.
template <class Row>
std::vector<Row> rows_of(const std::vector<Field>& fields, const std::string& name) {
    constexpr std::size_t width = sizeof(Row) / sizeof(double);
    const auto found = std::ranges::find(fields, name, &Field::name);
    if (found == fields.end() || found->width != width) return {};
    std::vector<Row> rows(found->values.size() / width);
    for (std::size_t i = 0; i < rows.size(); ++i) {
        std::copy_n(found->values.begin() + static_cast<std::ptrdiff_t>(width * i), width, rows[i].begin());
    }
    return rows;
}

Field as_field(std::string name, const std::vector<geometry::Point>& rows) {
    Field field{std::move(name), false, 3, {}};
    for (const auto& row : rows) field.values.insert(field.values.end(), row.begin(), row.end());
    return field;
}

}  // namespace

Answer answer_of(const adapters::SolverResults& results) {
    Answer answer;
    answer.rounding_N = results.rounding_N;
    if (results.moments.empty()) return answer;
    const auto& fields = results.moments.back().fields;
    answer.move_m = rows_of<geometry::Point>(fields, names::kMovement);
    answer.reaction_N = rows_of<geometry::Point>(fields, names::kReaction);
    answer.stress_Pa = rows_of<Stress>(fields, names::kStress);
    const auto ratio = std::ranges::find(fields, names::kVolumeRatio, &Field::name);
    if (ratio != fields.end()) answer.volume_ratio = ratio->values;
    return answer;
}

std::vector<double> von_mises(const std::vector<std::array<double, 6>>& stress_Pa) {
    std::vector<double> values;
    values.reserve(stress_Pa.size());
    for (const auto& [xx, yy, zz, xy, yz, xz] : stress_Pa) {
        const double pulls = (xx - yy) * (xx - yy) + (yy - zz) * (yy - zz) + (zz - xx) * (zz - xx);
        values.push_back(std::sqrt(pulls / 2.0 + 3.0 * (xy * xy + yz * yz + xz * xz)));
    }
    return values;
}

std::vector<Field> with_our_own(std::vector<Field> fields, const std::vector<geometry::Point>& fibres) {
    if (const auto stress = std::ranges::find(fields, names::kStress, &Field::name); stress != fields.end()) {
        Field ours{"von Mises stress (Pa)", false, 1, von_mises(rows_of<Stress>(fields, names::kStress))};
        fields.insert(stress + 1, std::move(ours));
    }
    if (!fibres.empty()) fields.push_back(as_field("fibres", fibres));
    return fields;
}

}  // namespace matrix::engine
