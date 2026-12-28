#include "apps/desktop/text.hpp"

#include <map>

namespace matrix::desktop {

QString label_of(const std::string& key) {
    static const std::map<QString, QString> units = {{"m", "m"}, {"m2", "m²"}, {"m3", "m³"},
                                                     {"s", "s"}, {"kg", "kg"}, {"n", "N"},
                                                     {"N", "N"}, {"pa", "Pa"}, {"Pa", "Pa"}};
    const auto line = key.rfind('_');
    const auto unit = line == std::string::npos ? units.end() : units.find(qs(key.substr(line + 1)));
    return unit == units.end() ? plain(key) : plain(key.substr(0, line)) + " (" + unit->second + ")";
}

}  // namespace matrix::desktop
