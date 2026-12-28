// Plain names and units for the values of a result.
#include <QCoreApplication>
#include <array>
#include <cmath>
#include <map>

#include "apps/desktop/text.hpp"
#include "apps/desktop/view/results_view.hpp"

namespace matrix::desktop {

ResultField describe_field(const std::string& array, int width, bool on_points) {
    ResultField field;
    field.array = array;
    field.on_points = on_points;
    field.width = width;
    const auto open = array.rfind(" (");
    const bool has_unit = open != std::string::npos && array.ends_with(')');
    if (has_unit) field.unit = array.substr(open + 2, array.size() - open - 3);
    field.label = plain(has_unit ? array.substr(0, open) : array);
    const auto size = QCoreApplication::translate("Results", "Overall size");
    if (width == 3) field.parts = {size, "X", "Y", "Z"};
    if (width == 6) field.parts = {"XX", "YY", "ZZ", "XY", "YZ", "XZ"};
    if (width == 9) field.parts = {"XX", "XY", "XZ", "YX", "YY", "YZ", "ZX", "ZY", "ZZ"};
    return field;
}

ShownUnit unit_for(const std::string& si_unit, double largest) {
    static const std::map<std::string, std::vector<ShownUnit>> scales = {
        {"Pa", {{"GPa", 1e-9}, {"MPa", 1e-6}, {"kPa", 1e-3}, {"Pa", 1.0}}},
        {"m", {{"m", 1.0}, {"mm", 1e3}, {"µm", 1e6}}},
        {"N", {{"kN", 1e-3}, {"N", 1.0}, {"mN", 1e3}}},
    };
    const auto found = scales.find(si_unit);
    if (found == scales.end()) return {si_unit, 1.0};
    for (const auto& scale : found->second) {
        if (std::abs(largest) * scale.factor >= 1.0) return scale;
    }
    return largest == 0.0 ? ShownUnit{si_unit, 1.0} : found->second.back();
}

}  // namespace matrix::desktop
