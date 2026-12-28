#pragma once

#include <QVTKOpenGLNativeWidget.h>
#include <vtkActor.h>
#include <vtkCamera.h>
#include <vtkCameraOrientationWidget.h>
#include <vtkCompositeDataDisplayAttributes.h>
#include <vtkCompositePolyDataMapper.h>
#include <vtkImplicitPlaneWidget2.h>
#include <vtkMultiBlockDataSet.h>
#include <vtkNew.h>
#include <vtkPlane.h>
#include <vtkRenderer.h>

#include <QRubberBand>
#include <QTimer>
#include <map>
#include <optional>
#include <set>
#include <vector>

#include "apps/desktop/view/load_shapes.hpp"
#include "apps/desktop/view/view_notes.hpp"

namespace matrix::desktop {

enum class ViewStyle { kSolid, kSeeThrough, kWireframe, kWithMesh };
enum class Direction { kFront, kBack, kLeft, kRight, kTop, kBottom, kCorner };

/// Shapes and meshes of the project. Everything here changes only what is seen, never the project.
class SceneView : public QWidget {
    Q_OBJECT
  public:
    explicit SceneView(QWidget* parent = nullptr);
    ~SceneView() override;

    /// Draws these items. Those that are drawn already are not read again.
    void draw_scene(const std::vector<Item>& items, const std::filesystem::path& project);
    void highlight(const QStringList& ids);
    void set_visibility(const QStringList& ids, bool show);
    void hide_others(const QStringList& ids);
    void show_all();
    [[nodiscard]] bool is_hidden(const QString& id) const { return hidden_.contains(id.toStdString()); }
    /// See-through is for the items, or for all when there are none. The others are for the whole view.
    void set_style(ViewStyle style, const QStringList& ids);
    /// Lines of the elements are shown while the view holds meshes, unless another style is chosen.
    void show_meshes(bool on);
    void fit(const QStringList& ids = {});
    void look_from(Direction direction);
    void previous_view();
    void set_section(bool on);
    [[nodiscard]] bool has_section() const { return section_on_; }
    void set_measure(bool on);
    void set_box_pick(bool on) { box_pick_ = on; }
    /// A click then tells the place on the surface, and leaves the selection as it is.
    void set_pick_places(bool on);
    /// Marks triangles, each with nine numbers in metres.
    void show_faces(const std::vector<std::vector<double>>& faces);
    [[nodiscard]] long long faces_shown() const { return faces_shown_; }
    void set_unit(const QString& unit, double metres);
    /// Colours of the theme.
    void restyle();

    /// The item drawn at this place of the widget, or empty.
    [[nodiscard]] QString pick(const QPoint& point);
    [[nodiscard]] QStringList pick_in(const QRect& area);
    /// The place on the surface under this point, in metres.
    [[nodiscard]] bool place_at(const QPoint& point, double place[3]);

    /// Saves what is seen.
    bool save_picture(const QString& file);
    [[nodiscard]] int drawn() const { return static_cast<int>(shapes_.size()); }
    [[nodiscard]] bool loading() const { return loader_.busy(); }
    [[nodiscard]] long long triangles() const { return triangles_; }
    [[nodiscard]] vtkCamera* camera() const { return renderer_->GetActiveCamera(); }
    [[nodiscard]] ViewNotes* notes() const { return notes_; }
    /// Draws as soon as the present action is done.
    void render();
    void render_now();  ///< and as well as it can

  signals:
    void picked(const QStringList& ids, bool add);
    void place_picked(const QString& id, double x, double y, double z, bool add);
    void menu_wanted(const QPoint& place);
    void load_progress(int done, int all);
    void cannot_draw(const QString& id, const QString& why);

  protected:
    bool eventFilter(QObject* object, QEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

  private:
    void render_quick();
    void take_shapes();
    void rebuild();
    void recolour();
    void draw_floor();
    void start_turning();
    void end_turning();
    void update_scale();
    void move_cut();
    void frame(const double box[6]);
    void remember_view();
    void bounds_of(const QStringList& ids, double bounds[6]) const;
    void add_measure(const QPoint& point);
    std::set<std::string> pick_blocks(int x0, int y0, int x1, int y1);

    QVTKOpenGLNativeWidget* widget_;
    ViewNotes* notes_;
    QRubberBand* band_;
    ShapeLoader loader_;
    std::map<std::string, Shape> shapes_;
    std::map<std::string, std::string> sources_;  ///< id to file and unit, to see what changed
    std::vector<std::string> order_;              ///< block number to id
    std::set<std::string> hidden_, clear_, chosen_;
    long long triangles_ = 0;

    vtkNew<vtkRenderer> renderer_;
    vtkNew<vtkMultiBlockDataSet> fine_, rough_;
    vtkNew<vtkCompositePolyDataMapper> mapper_;
    vtkNew<vtkCompositeDataDisplayAttributes> looks_;
    vtkNew<vtkActor> actor_, floor_, ruler_, faces_;
    long long faces_shown_ = 0;
    vtkNew<vtkCameraOrientationWidget> compass_;
    vtkNew<vtkPlane> cut_;
    vtkNew<vtkImplicitPlaneWidget2> cutter_;

    std::vector<vtkSmartPointer<vtkCamera>> before_;
    std::vector<std::array<double, 3>> measured_;
    QPoint pressed_;
    QTimer soon_, still_;
    std::optional<bool> slow_;  ///< the processor draws, because there is no graphics card
    bool fitted_ = false;
    bool box_pick_ = false;
    bool measure_ = false;
    bool pick_places_ = false;
    bool section_on_ = false;
    bool solid_ = true;
    bool meshes_ = false;
};

}  // namespace matrix::desktop
