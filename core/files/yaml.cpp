// LOCAL STAND-IN, never committed
#include "core/files/yaml.hpp"
#include <yaml-cpp/yaml.h>
namespace matrix::yaml {
static Json conv(const YAML::Node& n) {
    if (n.IsMap()) { Json o = Json::object(); for (auto it = n.begin(); it != n.end(); ++it) o[it->first.Scalar()] = conv(it->second); return o; }
    if (n.IsSequence()) { Json a = Json::array(); for (std::size_t i = 0; i < n.size(); ++i) a.push_back(conv(n[i])); return a; }
    if (!n.IsScalar()) return nullptr;
    if (n.Tag() == "!") return n.Scalar();
    const Json j = Json::parse(n.Scalar(), nullptr, false);
    return j.is_number() || j.is_boolean() ? j : Json(n.Scalar());
}
Outcome<Json> read(const std::string& text, const std::string& name) {
    try { return conv(YAML::Load(text)); } catch (const YAML::Exception& e) {
        return Problem{"E-CONFIG", name + ", line " + std::to_string(e.mark.line + 1) + ": " + e.msg, "Correct it"}; }
}
std::string write(const Json& value, int) { return value.dump(2) + "\n"; }
}
