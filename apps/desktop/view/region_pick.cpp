#include "apps/desktop/view/region_pick.hpp"

#include "apps/desktop/text.hpp"
#include "apps/desktop/view/scene_view.hpp"

namespace matrix::desktop {

RegionPick::RegionPick(Session& session, SceneView* scene, QObject* parent)
    : QObject(parent), session_(session), scene_(scene) {
    connect(scene_, &SceneView::place_picked, this, &RegionPick::take);
}

void RegionPick::set_level(const QString& level) {
    level_ = level;
    scene_->set_pick_places(level != "part");
    clear();
}

void RegionPick::clear() {
    part_.clear();
    rules_ = Json::array();
    scene_->show_faces({});
    emit told(level_ == "part" ? QString() : tr("Click a face. Hold Ctrl to add more"));
}

Json RegionPick::chosen() const {
    if (rules_.empty()) return Json::object();
    return {{"part", part_}, {"faces", rules_.dump()}};
}

void RegionPick::take(const QString& id, double x, double y, double z, bool add) {
    const auto item = session_.find(id.toStdString());
    if (!item) return clear();
    const auto part = item.value().kind == "mesh" ? item.value().parent : item.value().id;
    if (!add || part != part_) rules_ = Json::array();
    part_ = part;
    constexpr double kEdge = 0.35, kSide = 0.9;  // radians: 20 degrees at an edge, or 50 from the first face
    Json rule{{"by", level_ == "face"    ? "place"
                     : level_ == "patch" ? "grow"
                                         : "patch"},
              {"place", {x, y, z}}};
    if (level_ != "face") rule["angle_rad"] = level_ == "patch" ? kEdge : kSide;
    rules_.push_back(std::move(rule));
    show_choice();
}

void RegionPick::show_choice() {
    const auto found =
        session_.execute({"MeasureRegion", {{"part", part_}, {"faces", rules_}, {"corners", true}}});
    if (!found) {
        scene_->show_faces({});
        emit told(qs(found.problem().text));
        return;
    }
    const auto& value = found.value().value;
    scene_->show_faces(value["corners_m"].get<std::vector<std::vector<double>>>());
    emit told(tr("%1 faces, %2 cm². Name them with Name region")
                  .arg(value["count"].get<int>())
                  .arg(1e4 * value["area_m2"].get<double>(), 0, 'g', 3));
}

}  // namespace matrix::desktop
