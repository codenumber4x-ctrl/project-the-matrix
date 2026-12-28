// What the pointer does in the 3D view: choosing, measuring, and the menu.
#include <vtkCellArray.h>
#include <vtkHardwareSelector.h>
#include <vtkInformation.h>
#include <vtkPoints.h>
#include <vtkPolyDataMapper.h>
#include <vtkProperty.h>
#include <vtkRenderWindow.h>
#include <vtkSelection.h>
#include <vtkSelectionNode.h>

#include <QMouseEvent>
#include <cmath>

#include "apps/desktop/layout.hpp"
#include "apps/desktop/text.hpp"
#include "apps/desktop/view/scene_view.hpp"

namespace matrix::desktop {

namespace {
constexpr int kStill = 4;  // pixels. A click that moves less than this is not a drag
}

std::set<std::string> SceneView::pick_blocks(int x0, int y0, int x1, int y1) {
    std::set<std::string> found;
    const int* size = renderer_->GetSize();
    if (shapes_.empty() || size[0] < 1 || size[1] < 1) return found;
    const auto inside = [](int value, int most) {
        return static_cast<unsigned>(std::clamp(value, 0, most - 1));
    };
    vtkNew<vtkHardwareSelector> selector;
    selector->SetRenderer(renderer_);
    selector->SetFieldAssociation(vtkDataObject::FIELD_ASSOCIATION_CELLS);
    selector->SetArea(inside(x0, size[0]), inside(y0, size[1]), inside(x1, size[0]), inside(y1, size[1]));
    const auto selection = vtkSmartPointer<vtkSelection>::Take(selector->Select());
    for (unsigned i = 0; selection && i < selection->GetNumberOfNodes(); ++i) {
        auto* facts = selection->GetNode(i)->GetProperties();
        if (!facts->Has(vtkSelectionNode::COMPOSITE_INDEX())) continue;
        // Number 0 is the whole scene, so the first block has number 1.
        const int block = facts->Get(vtkSelectionNode::COMPOSITE_INDEX()) - 1;
        if (block >= 0 && block < static_cast<int>(order_.size()))
            found.insert(order_[static_cast<std::size_t>(block)]);
    }
    return found;
}

QString SceneView::pick(const QPoint& point) {
    const double ratio = widget_->devicePixelRatioF();
    const int x = static_cast<int>(point.x() * ratio);
    const int y = static_cast<int>((widget_->height() - 1 - point.y()) * ratio);
    const auto found = pick_blocks(x, y, x, y);
    return found.empty() ? QString() : qs(*found.begin());
}

QStringList SceneView::pick_in(const QRect& area) {
    const double ratio = widget_->devicePixelRatioF();
    const auto box = area.normalized();
    const auto across = [&](int x) { return static_cast<int>(x * ratio); };
    const auto up = [&](int y) { return static_cast<int>((widget_->height() - 1 - y) * ratio); };
    QStringList ids;
    for (const auto& id :
         pick_blocks(across(box.left()), up(box.bottom()), across(box.right()), up(box.top()))) {
        ids << qs(id);
    }
    return ids;
}

bool SceneView::place_at(const QPoint& point, double place[3]) {
    const double ratio = widget_->devicePixelRatioF();
    const int x = static_cast<int>(point.x() * ratio);
    const int y = static_cast<int>((widget_->height() - 1 - point.y()) * ratio);
    render();
    const double depth = renderer_->GetZ(x, y);
    if (depth >= 1.0) return false;
    renderer_->SetDisplayPoint(x, y, depth);
    renderer_->DisplayToWorld();
    const double* world = renderer_->GetWorldPoint();
    for (int i = 0; i < 3; ++i) place[i] = world[i] / world[3];
    return true;
}

void SceneView::set_measure(bool on) {
    measure_ = on;
    measured_.clear();
    ruler_->VisibilityOff();
    notes_->set_measure(on ? tr("Click two points") : QString());
    widget_->setCursor(on ? Qt::CrossCursor : Qt::ArrowCursor);
    render();
}

void SceneView::set_pick_places(bool on) {
    pick_places_ = on;
    widget_->setCursor(on ? Qt::CrossCursor : Qt::ArrowCursor);
}

void SceneView::show_faces(const std::vector<std::vector<double>>& faces) {
    faces_shown_ = static_cast<long long>(faces.size());
    faces_->SetVisibility(!faces.empty());
    vtkNew<vtkPoints> points;
    vtkNew<vtkCellArray> cells;
    for (const auto& face : faces) {
        vtkIdType corners[3];
        for (std::size_t i = 0; i < 3; ++i) corners[i] = points->InsertNextPoint(&face[3 * i]);
        cells->InsertNextCell(3, corners);
    }
    vtkNew<vtkPolyData> drawn;
    drawn->SetPoints(points);
    drawn->SetPolys(cells);
    vtkNew<vtkPolyDataMapper> mapper;
    mapper->SetInputData(drawn);
    mapper->SetResolveCoincidentTopologyToPolygonOffset();
    mapper->SetRelativeCoincidentTopologyPolygonOffsetParameters(-2, -2000);
    faces_->SetMapper(mapper);
    faces_->GetProperty()->SetColor(0.98, 0.62, 0.2);
    faces_->GetProperty()->SetAmbient(0.5);
    faces_->PickableOff();
    render();
}

void SceneView::add_measure(const QPoint& point) {
    std::array<double, 3> place{};
    if (!place_at(point, place.data())) {
        notes_->set_measure(tr("There is nothing under the pointer. Click on a part"));
        return;
    }
    if (measured_.size() == 2) measured_.clear();
    measured_.push_back(place);
    if (measured_.size() < 2) {
        notes_->set_measure(tr("Click the second point"));
        return;
    }
    vtkNew<vtkPoints> points;
    vtkNew<vtkCellArray> lines;
    double square = 0.0;
    vtkIdType ends[2];
    for (std::size_t i = 0; i < 2; ++i) ends[i] = points->InsertNextPoint(measured_[i].data());
    for (std::size_t i = 0; i < 3; ++i) square += std::pow(measured_[1][i] - measured_[0][i], 2);
    lines->InsertNextCell(2, ends);
    vtkNew<vtkPolyData> line;
    line->SetPoints(points);
    line->SetLines(lines);
    vtkNew<vtkPolyDataMapper> mapper;
    mapper->SetInputData(line);
    mapper->SetRelativeCoincidentTopologyLineOffsetParameters(0, -60000);
    ruler_->SetMapper(mapper);
    ruler_->GetProperty()->SetColor(0.35, 0.66, 0.94);
    ruler_->GetProperty()->SetLineWidth(3);
    ruler_->GetProperty()->LightingOff();
    ruler_->VisibilityOn();
    notes_->set_measure(tr("Distance: %1").arg(notes_->in_unit(std::sqrt(square))));
    render();
}

bool SceneView::eventFilter(QObject* object, QEvent* event) {
    if (event->type() == QEvent::MouseButtonPress) {
        const auto* mouse = static_cast<QMouseEvent*>(event);
        pressed_ = mouse->position().toPoint();
        if (box_pick_ && mouse->button() == Qt::LeftButton) {
            band_->setGeometry(QRect(pressed_, QSize()));
            band_->show();
            return true;
        }
        // The right button opens a menu, so it must not start to zoom.
        if (mouse->button() == Qt::RightButton) return true;
    }
    if (event->type() == QEvent::MouseMove && band_->isVisible()) {
        band_->setGeometry(
            QRect(pressed_, static_cast<QMouseEvent*>(event)->position().toPoint()).normalized());
        return true;
    }
    if (event->type() == QEvent::ContextMenu) return true;
    if (event->type() == QEvent::MouseButtonRelease) {
        const auto* mouse = static_cast<QMouseEvent*>(event);
        const QPoint point = mouse->position().toPoint();
        const bool still = (point - pressed_).manhattanLength() < kStill;
        const bool add = mouse->modifiers().testAnyFlags(Qt::ControlModifier | Qt::ShiftModifier);
        if (band_->isVisible()) {
            band_->hide();
            emit picked(pick_in(QRect(pressed_, point)), add);
            return true;
        }
        if (mouse->button() == Qt::RightButton) {
            if (still) emit menu_wanted(mouse->globalPosition().toPoint());
            return true;
        }
        if (still && mouse->button() == Qt::LeftButton) {
            // The view's own turning must end first, so this runs after the event.
            QTimer::singleShot(0, this, [this, point, add] {
                if (measure_) {
                    add_measure(point);
                } else if (pick_places_) {
                    double place[3];
                    const QString id = pick(point);
                    if (!id.isEmpty() && place_at(point, place))
                        emit place_picked(id, place[0], place[1], place[2], add);
                } else {
                    const QString id = pick(point);
                    emit picked(id.isEmpty() ? QStringList() : QStringList(id), add);
                }
            });
        }
    }
    return QWidget::eventFilter(object, event);
}

}  // namespace matrix::desktop
