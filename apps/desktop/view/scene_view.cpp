#include "apps/desktop/view/scene_view.hpp"

#include <vtkCameraOrientationRepresentation.h>
#include <vtkCellArray.h>
#include <vtkCommand.h>
#include <vtkGenericOpenGLRenderWindow.h>
#include <vtkImplicitPlaneRepresentation.h>
#include <vtkInteractorStyleTrackballCamera.h>
#include <vtkMath.h>
#include <vtkPoints.h>
#include <vtkPolyDataMapper.h>
#include <vtkProperty.h>
#include <vtkRenderWindowInteractor.h>

#include <QOpenGLContext>
#include <QOpenGLFunctions>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>

#include "apps/desktop/layout.hpp"
#include "apps/desktop/text.hpp"

namespace matrix::desktop {

namespace {

constexpr long long kManyTriangles = 400'000;  // above this, a rough version is shown while the view turns
constexpr std::size_t kViewsKept = 30;
constexpr int kSmoothEdges = 4;   // samples of each pixel
constexpr int kStillAfter = 400;  // ms without a change
const QColor kChosen("#f0912d");

void set_background(vtkRenderer* renderer) {
    const auto as_double = [](const QColor& c) { return std::array{c.redF(), c.greenF(), c.blueF()}; };
    const auto sky = as_double(colours().sky);
    const auto ground = as_double(colours().ground);
    renderer->GradientBackgroundOn();
    renderer->SetBackground2(sky[0], sky[1], sky[2]);
    renderer->SetBackground(ground[0], ground[1], ground[2]);
}

}  // namespace

SceneView::SceneView(QWidget* parent) : QWidget(parent), widget_(new QVTKOpenGLNativeWidget) {
    auto* column = new QVBoxLayout(this);
    column->setContentsMargins(0, 0, 0, 0);
    column->addWidget(widget_);
    widget_->setObjectName("view3d");
    widget_->setAccessibleName(tr("3D view"));
    widget_->setAccessibleDescription(tr("The outline lists everything that is drawn here"));
    widget_->setFocusPolicy(Qt::StrongFocus);
    widget_->setMinimumSize(200, 120);
    notes_ = new ViewNotes(widget_);
    band_ = new QRubberBand(QRubberBand::Rectangle, widget_);

    vtkNew<vtkGenericOpenGLRenderWindow> window;
    window->SetMultiSamples(kSmoothEdges);
    widget_->setRenderWindow(window);
    window->AddRenderer(renderer_);
    window->GetInteractor()->SetInteractorStyle(vtkSmartPointer<vtkInteractorStyleTrackballCamera>::New());

    mapper_->SetInputDataObject(fine_);
    mapper_->SetCompositeDataDisplayAttributes(looks_);
    mapper_->ScalarVisibilityOff();
    actor_->SetMapper(mapper_);
    actor_->GetProperty()->SetAmbient(0.12);
    actor_->GetProperty()->SetDiffuse(0.88);
    actor_->GetProperty()->SetSpecular(0.18);
    actor_->GetProperty()->SetSpecularPower(22);
    actor_->GetProperty()->SetEdgeColor(0.12, 0.14, 0.16);
    actor_->GetProperty()->SetEdgeOpacity(0.4);  // small elements must not turn a part black
    renderer_->AddActor(actor_);
    floor_->PickableOff();
    ruler_->PickableOff();
    ruler_->VisibilityOff();
    renderer_->AddActor(floor_);
    renderer_->AddActor(ruler_);
    renderer_->AddActor(faces_);
    faces_->VisibilityOff();

    compass_->SetParentRenderer(renderer_);
    compass_->SetInteractor(window->GetInteractor());
    compass_->CreateDefaultRepresentation();
    compass_->AnimateOff();
    auto* place = vtkCameraOrientationRepresentation::SafeDownCast(compass_->GetRepresentation());
    place->AnchorToUpperRight();
    place->SetSize(90, 90);
    compass_->On();

    cutter_->SetInteractor(window->GetInteractor());
    vtkNew<vtkImplicitPlaneRepresentation> plane;
    plane->SetPlaceFactor(1.0);
    plane->OutlineTranslationOff();
    plane->ScaleEnabledOff();
    plane->SetDrawOutline(false);
    plane->GetPlaneProperty()->SetOpacity(0.12);
    cutter_->SetRepresentation(plane);

    auto* interactor = window->GetInteractor();
    auto* style = interactor->GetInteractorStyle();
    style->AddObserver(vtkCommand::StartInteractionEvent, this, &SceneView::start_turning);
    style->AddObserver(vtkCommand::EndInteractionEvent, this, &SceneView::end_turning);
    renderer_->AddObserver(vtkCommand::EndEvent, this, &SceneView::update_scale);
    cutter_->AddObserver(vtkCommand::InteractionEvent, this, &SceneView::move_cut);

    widget_->installEventFilter(this);
    connect(&loader_, &ShapeLoader::loaded, this, &SceneView::take_shapes);
    connect(&loader_, &ShapeLoader::progress, this, &SceneView::load_progress);
    set_background(renderer_);
    // One action can ask for several drawings. Only the last one counts, and the lists answer before it.
    soon_.setSingleShot(true);
    soon_.setInterval(0);
    connect(&soon_, &QTimer::timeout, this, &SceneView::render_quick);
    still_.setSingleShot(true);
    still_.setInterval(kStillAfter);
    connect(&still_, &QTimer::timeout, this, &SceneView::render_now);
}

SceneView::~SceneView() { loader_.stop(); }

void SceneView::render() { soon_.start(); }

void SceneView::render_now() {
    soon_.stop();
    still_.stop();
    widget_->renderWindow()->SetMultiSamples(kSmoothEdges);
    widget_->renderWindow()->Render();
}

/// Without a graphics card, smooth edges double the time. They then come when nothing changes any more.
void SceneView::render_quick() {
    if (!slow_) {
        widget_->makeCurrent();
        const auto* name =
            reinterpret_cast<const char*>(widget_->context()->functions()->glGetString(GL_RENDERER));
        const QString card = QString::fromLatin1(name);
        slow_ = card.contains("llvmpipe") || card.contains("softpipe");
    }
    if (*slow_) {
        widget_->renderWindow()->SetMultiSamples(0);
        still_.start();
    }
    widget_->renderWindow()->Render();
}

void SceneView::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    notes_->resize(size());
    if (shapes_.empty() || !before_.empty()) return;
    look_from(Direction::kCorner);  // until the view is turned, the whole model stays in it
    before_.clear();
}

void SceneView::restyle() {
    set_background(renderer_);
    draw_floor();
    render();
}

void SceneView::draw_scene(const std::vector<Item>& items, const std::filesystem::path& project) {
    std::set<std::string> wanted;
    std::vector<Item> missing;
    bool changed = false;
    for (const auto& item : items) {
        const auto file = shape_file_of(item, project);
        if (file.path.empty() || item.state == "missing") continue;
        wanted.insert(item.id);
        std::error_code error;
        const auto time = std::filesystem::last_write_time(file.path, error).time_since_epoch().count();
        const std::string source =
            file.path.string() + "|" + file.unit + "|" + std::to_string(error ? 0 : time);
        const auto known = shapes_.find(item.id);
        if (known != shapes_.end() && sources_[item.id] == source) {
            const QColor colour = colour_of(item);
            changed = changed || known->second.colour != colour;
            known->second.colour = colour;
            continue;
        }
        sources_[item.id] = source;
        missing.push_back(item);
    }
    const auto before = shapes_.size();
    std::erase_if(shapes_, [&](const auto& one) { return !wanted.contains(one.first); });
    if (shapes_.empty()) fitted_ = false;
    if (shapes_.size() != before || changed) rebuild();
    if (!missing.empty()) {
        loader_.load(std::move(missing), project);
    } else {
        loader_.stop();
        render();
    }
}

void SceneView::take_shapes() {
    for (auto& shape : loader_.take()) {
        if (!shape.fine) emit cannot_draw(qs(shape.id), qs(shape.problem));
        if (shape.fine) shapes_[shape.id] = std::move(shape);
    }
    rebuild();
    if (!fitted_ || loader_.busy()) {
        look_from(Direction::kCorner);
        before_.clear();
    }
    if (!loader_.busy()) fitted_ = true;
    render();
}

void SceneView::rebuild() {
    order_.clear();
    triangles_ = 0;
    fine_->SetNumberOfBlocks(0);
    rough_->SetNumberOfBlocks(0);
    unsigned block = 0;
    for (const auto& [id, shape] : shapes_) {
        fine_->SetBlock(block, shape.fine);
        rough_->SetBlock(block, shape.rough);
        order_.push_back(id);
        triangles_ += shape.fine->GetNumberOfPolys();
        ++block;
    }
    fine_->Modified();
    rough_->Modified();
    recolour();
    draw_floor();
}

void SceneView::recolour() {
    looks_->RemoveBlockVisibilities();
    looks_->RemoveBlockColors();
    looks_->RemoveBlockOpacities();
    for (const auto& [id, shape] : shapes_) {
        const QColor colour = chosen_.contains(id) ? kChosen : shape.colour;
        const std::array<double, 3> rgb{colour.redF(), colour.greenF(), colour.blueF()};
        const bool clear = clear_.contains(id) && !chosen_.contains(id);
        for (vtkDataObject* data :
             {static_cast<vtkDataObject*>(shape.fine), static_cast<vtkDataObject*>(shape.rough)}) {
            looks_->SetBlockColor(data, rgb.data());
            looks_->SetBlockVisibility(data, !hidden_.contains(id));
            looks_->SetBlockOpacity(data, clear ? 0.25 : 1.0);
        }
    }
    looks_->Modified();
    mapper_->Modified();
}

void SceneView::draw_floor() {
    double box[6];
    bounds_of({}, box);
    floor_->SetVisibility(!shapes_.empty());
    if (shapes_.empty()) return;
    // Lines 1, 2, or 5 times a power of ten apart, under the lowest point.
    const double size = std::max({box[1] - box[0], box[3] - box[2], box[5] - box[4]});
    const double power = std::pow(10.0, std::floor(std::log10(size / 8)));
    const double step = size / 8 / power > 5 ? 10 * power : size / 8 / power > 2 ? 5 * power : 2 * power;
    constexpr int kLines = 12;
    const double x = std::round((box[0] + box[1]) / 2 / step) * step;
    const double y = std::round((box[2] + box[3]) / 2 / step) * step;
    vtkNew<vtkPoints> points;
    vtkNew<vtkCellArray> lines;
    for (int i = -kLines; i <= kLines; ++i) {
        const double far = kLines * step;
        for (const auto& [a, b, c, d] : {std::array{x + i * step, y - far, x + i * step, y + far},
                                         std::array{x - far, y + i * step, x + far, y + i * step}}) {
            const vtkIdType ends[2] = {points->InsertNextPoint(a, b, box[4]),
                                       points->InsertNextPoint(c, d, box[4])};
            lines->InsertNextCell(2, ends);
        }
    }
    vtkNew<vtkPolyData> grid;
    grid->SetPoints(points);
    grid->SetLines(lines);
    vtkNew<vtkPolyDataMapper> mapper;
    mapper->SetInputData(grid);
    floor_->SetMapper(mapper);
    floor_->UseBoundsOff();
    const QColor line = colours().line;
    floor_->GetProperty()->SetColor(line.redF(), line.greenF(), line.blueF());
    floor_->GetProperty()->SetOpacity(is_light() ? 0.6 : 0.45);
    floor_->GetProperty()->LightingOff();
}

void SceneView::start_turning() {
    remember_view();
    still_.stop();
    if (slow_.value_or(false)) widget_->renderWindow()->SetMultiSamples(0);
    if (triangles_ >= kManyTriangles) mapper_->SetInputDataObject(rough_);
}

void SceneView::end_turning() {
    if (triangles_ >= kManyTriangles) mapper_->SetInputDataObject(fine_);
    render();
}

void SceneView::update_scale() {
    if (shapes_.empty()) return;
    const double half = vtkMath::RadiansFromDegrees(camera()->GetViewAngle() / 2);
    notes_->set_scale(2 * camera()->GetDistance() * std::tan(half) / std::max(1, widget_->height()));
}

void SceneView::move_cut() {
    vtkImplicitPlaneRepresentation::SafeDownCast(cutter_->GetRepresentation())->GetPlane(cut_);
}

void SceneView::highlight(const QStringList& ids) {
    std::set<std::string> now;
    for (const auto& id : ids) now.insert(id.toStdString());
    if (now == chosen_) return;
    chosen_ = std::move(now);
    recolour();
    render();
}

void SceneView::set_visibility(const QStringList& ids, bool show) {
    for (const auto& id : ids) {
        if (show) {
            hidden_.erase(id.toStdString());
        } else {
            hidden_.insert(id.toStdString());
        }
    }
    recolour();
    render();
}

void SceneView::hide_others(const QStringList& ids) {
    hidden_.clear();
    for (const auto& [id, shape] : shapes_) {
        if (!ids.contains(qs(id))) hidden_.insert(id);
    }
    recolour();
    render();
}

void SceneView::show_all() {
    hidden_.clear();
    clear_.clear();
    recolour();
    render();
}

void SceneView::set_style(ViewStyle style, const QStringList& ids) {
    if (style == ViewStyle::kSeeThrough) {
        for (const auto& [id, shape] : shapes_) {
            if (ids.isEmpty() || ids.contains(qs(id))) clear_.insert(id);
        }
    } else {
        clear_.clear();
    }
    auto* look = actor_->GetProperty();
    look->SetRepresentation(style == ViewStyle::kWireframe ? VTK_WIREFRAME : VTK_SURFACE);
    solid_ = style == ViewStyle::kSolid;
    look->SetEdgeVisibility(style == ViewStyle::kWithMesh || (solid_ && meshes_));
    recolour();
    render();
}

void SceneView::show_meshes(bool on) {
    meshes_ = on;
    if (solid_) actor_->GetProperty()->SetEdgeVisibility(on);
}

void SceneView::bounds_of(const QStringList& ids, double bounds[6]) const {
    vtkMath::UninitializeBounds(bounds);
    for (const auto& [id, shape] : shapes_) {
        if (ids.isEmpty() ? hidden_.contains(id) : !ids.contains(qs(id))) continue;
        double box[6];
        shape.fine->GetBounds(box);
        for (int i = 0; i < 6; i += 2) {
            const bool first = bounds[i] > bounds[i + 1];
            bounds[i] = first ? box[i] : std::min(bounds[i], box[i]);
            bounds[i + 1] = first ? box[i + 1] : std::max(bounds[i + 1], box[i + 1]);
        }
    }
}

/// Moves the camera, without turning it, until the box just fills the view.
void SceneView::frame(const double box[6]) {
    std::array<double, 3> ahead{};
    std::array<double, 3> right{};
    std::array<double, 3> up{};
    camera()->OrthogonalizeViewUp();
    camera()->GetDirectionOfProjection(ahead.data());
    camera()->GetViewUp(up.data());
    vtkMath::Cross(ahead, up, right);
    const double high = std::tan(vtkMath::RadiansFromDegrees(camera()->GetViewAngle() / 2));
    const double wide = high * widget_->width() / std::max(1, widget_->height());
    const std::array<double, 3> middle{(box[0] + box[1]) / 2, (box[2] + box[3]) / 2, (box[4] + box[5]) / 2};
    double far = 0;
    for (int corner = 0; corner < 8; ++corner) {
        const std::array<double, 3> from{box[corner & 1] - middle[0], box[2 + (corner >> 1 & 1)] - middle[1],
                                         box[4 + (corner >> 2 & 1)] - middle[2]};
        const double side =
            std::max(std::abs(vtkMath::Dot(from, right)) / wide, std::abs(vtkMath::Dot(from, up)) / high);
        far = std::max(far, side - vtkMath::Dot(from, ahead));
    }
    far *= 1.06;
    camera()->SetFocalPoint(middle.data());
    camera()->SetPosition(middle[0] - far * ahead[0], middle[1] - far * ahead[1], middle[2] - far * ahead[2]);
    renderer_->ResetCameraClippingRange();
    render();
}

void SceneView::fit(const QStringList& ids) {
    double bounds[6];
    bounds_of(ids, bounds);
    if (!vtkMath::AreBoundsInitialized(bounds)) return;
    remember_view();
    frame(bounds);
}

void SceneView::look_from(Direction direction) {
    double box[6];
    bounds_of({}, box);
    if (!vtkMath::AreBoundsInitialized(box)) return;
    remember_view();
    // Z points up and the body looks along -Y, as in BodyParts3D and Z-Anatomy.
    constexpr std::array<std::array<double, 3>, 7> kFrom{
        {{0, -1, 0}, {0, 1, 0}, {1, 0, 0}, {-1, 0, 0}, {0, 0, 1}, {0, 0, -1}, {-0.45, -1, 0.25}}};
    const auto& from = kFrom[static_cast<std::size_t>(direction)];
    const bool steep = direction == Direction::kTop || direction == Direction::kBottom;
    const std::array<double, 3> middle{(box[0] + box[1]) / 2, (box[2] + box[3]) / 2, (box[4] + box[5]) / 2};
    camera()->SetFocalPoint(middle.data());
    camera()->SetPosition(middle[0] + from[0], middle[1] + from[1], middle[2] + from[2]);
    camera()->SetViewUp(0, steep ? 1 : 0, steep ? 0 : 1);
    frame(box);
}

void SceneView::remember_view() {
    auto copy = vtkSmartPointer<vtkCamera>::New();
    copy->DeepCopy(camera());
    before_.push_back(copy);
    if (before_.size() > kViewsKept) before_.erase(before_.begin());
}

void SceneView::previous_view() {
    if (before_.empty()) return;
    camera()->DeepCopy(before_.back());
    before_.pop_back();
    renderer_->ResetCameraClippingRange();
    render();
}

void SceneView::set_section(bool on) {
    section_on_ = on && !shapes_.empty();
    mapper_->RemoveAllClippingPlanes();
    if (section_on_) {
        double box[6];
        bounds_of({}, box);
        auto* plane = vtkImplicitPlaneRepresentation::SafeDownCast(cutter_->GetRepresentation());
        plane->PlaceWidget(box);
        plane->SetOrigin((box[0] + box[1]) / 2, (box[2] + box[3]) / 2, (box[4] + box[5]) / 2);
        plane->SetNormal(0, 1, 0);
        plane->GetPlane(cut_);
        mapper_->AddClippingPlane(cut_);
        actor_->GetProperty()->BackfaceCullingOff();
    }
    cutter_->SetEnabled(section_on_);
    render();
}

void SceneView::set_unit(const QString& unit, double metres) { notes_->set_unit(unit, metres); }

bool SceneView::save_picture(const QString& file) {
    render_now();
    return widget_->grab().save(file);
}

}  // namespace matrix::desktop
