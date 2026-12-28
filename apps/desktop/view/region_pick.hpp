#pragma once

#include <QObject>

#include "core/commands/session.hpp"

namespace matrix::desktop {

class SceneView;

/// Faces of one part, chosen with clicks in the 3D view, until they get a name.
class RegionPick : public QObject {
    Q_OBJECT
  public:
    RegionPick(Session& session, SceneView* scene, QObject* parent = nullptr);

    /// What a click chooses: part, face, patch (up to an edge), or side.
    void set_level(const QString& level);
    void clear();
    /// Inputs of NameRegion for the present choice, or empty.
    [[nodiscard]] Json chosen() const;

  signals:
    void told(const QString& text);

  private:
    void take(const QString& id, double x, double y, double z, bool add);
    void show_choice();

    Session& session_;
    SceneView* scene_;
    QString level_ = "part";
    std::string part_;
    Json rules_ = Json::array();
};

}  // namespace matrix::desktop
