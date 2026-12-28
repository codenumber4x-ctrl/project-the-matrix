#include "apps/desktop/view/results_view.hpp"

#include <pqActiveObjects.h>
#include <pqAnimationManager.h>
#include <pqAnimationScene.h>
#include <pqApplicationCore.h>
#include <pqApplyBehavior.h>
#include <pqDataRepresentation.h>
#include <pqObjectBuilder.h>
#include <pqOutputPort.h>
#include <pqPVApplicationCore.h>
#include <pqParaViewMenuBuilders.h>
#include <pqPipelineBrowserWidget.h>
#include <pqPipelineSource.h>
#include <pqPropertiesPanel.h>
#include <pqRenderView.h>
#include <pqServer.h>
#include <pqTimeKeeper.h>
#include <vtkCamera.h>
#include <vtkErrorCode.h>
#include <vtkPVArrayInformation.h>
#include <vtkPVDataInformation.h>
#include <vtkPVDataSetAttributesInformation.h>
#include <vtkPVTemporalDataInformation.h>
#include <vtkSMColorMapEditorHelper.h>
#include <vtkSMOutputPort.h>
#include <vtkSMParaViewPipelineControllerWithRendering.h>
#include <vtkSMPropertyHelper.h>
#include <vtkSMProxyManager.h>
#include <vtkSMReaderFactory.h>
#include <vtkSMRenderViewProxy.h>
#include <vtkSMSaveScreenshotProxy.h>
#include <vtkSMSessionProxyManager.h>
#include <vtkSMSourceProxy.h>
#include <vtkSMTransferFunctionManager.h>
#include <vtkSMTransferFunctionProxy.h>
#include <vtkSMWriterFactory.h>

#include <QAbstractItemModel>
#include <QFileInfo>
#include <QScopedValueRollback>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>

#include "apps/desktop/layout.hpp"
#include "apps/desktop/text.hpp"
#include "apps/desktop/view/paraview_core.hpp"

namespace matrix::desktop {

namespace {

constexpr double kMostlyFlat = 1e-300;

void set_number(vtkSMProxy* proxy, const char* name, double value) {
    vtkSMPropertyHelper(proxy, name, true).Set(value);
}
void set_whole(vtkSMProxy* proxy, const char* name, int value) {
    vtkSMPropertyHelper(proxy, name, true).Set(value);
}
void set_text(vtkSMProxy* proxy, const char* name, const std::string& value) {
    vtkSMPropertyHelper(proxy, name, true).Set(value.c_str());
}
void set_colour(vtkSMProxy* proxy, const char* name, const QColor& colour) {
    const double rgb[3] = {colour.redF(), colour.greenF(), colour.blueF()};
    vtkSMPropertyHelper(proxy, name, true).Set(rgb, 3);
}

const char* known_reader(const QString& file) {
    const QString end = QFileInfo(file).suffix().toLower();
    if (end == "vtu") return "XMLUnstructuredGridReader";
    if (end == "vtp") return "XMLPolyDataReader";
    if (end == "vtkhdf" || end == "hdf") return "VTKHDFReader";
    if (end == "pvd") return "PVDReader";
    if (end == "stl") return "stlreader";
    return nullptr;
}

}  // namespace

ResultsView::ResultsView(QMainWindow* window, QWidget* parent) : QWidget(parent) {
    pqServer* server = paraview_core::start(window);
    pipeline_ = new pqPipelineBrowserWidget(window);
    properties_ = new pqPropertiesPanel(window);
    auto* apply = new pqApplyBehavior(this);
    apply->registerPanel(properties_);
    auto* builder = pqApplicationCore::instance()->getObjectBuilder();
    view_ = qobject_cast<pqRenderView*>(builder->createView(pqRenderView::renderViewType(), server));
    connect(builder, &pqObjectBuilder::filterCreated, this, [this] {
        if (!opening_) emit filter_added();
    });
    auto* column = new QVBoxLayout(this);
    column->setContentsMargins(0, 0, 0, 0);
    column->addWidget(view_->widget());
    pipeline_->setRootIndex(pipeline_->getModel()->index(0, 0));  // without the line of the server
    pqActiveObjects::instance().setActiveView(view_);
    pipeline_->setActiveView(view_);
    connect(&pqActiveObjects::instance(), &pqActiveObjects::viewChanged, pipeline_,
            &pqPipelineBrowserWidget::setActiveView);
    restyle();
}

ResultsView::~ResultsView() {
    if (!paraview_core::started() || !view_) return;
    close_file();
    pqApplicationCore::instance()->getObjectBuilder()->destroy(view_);
}

std::optional<Problem> ResultsView::open_file(const QString& file, const QString& name) {
    const auto problem = [&](const char* why, const char* fix) {
        return Problem{"E-FORMAT", (file + tr(why)).toStdString(), tr(fix).toStdString()};
    };
    if (!QFileInfo::exists(file)) {
        return Problem{"E-NOTFOUND", tr("There is no file %1").arg(file).toStdString(),
                       tr("Run the study again, or choose another file").toStdString()};
    }
    auto* builder = pqApplicationCore::instance()->getObjectBuilder();
    auto* server = pqActiveObjects::instance().activeServer();
    std::string group = "sources";
    std::string reader = known_reader(file) ? known_reader(file) : "";
    if (reader.empty()) {
        // The first reader that can open it, in place of ParaView's question window.
        auto* factory = vtkSMProxyManager::GetProxyManager()->GetReaderFactory();
        if (!factory->CanReadFile(file.toUtf8().constData(), server->session())) {
            return problem(" cannot be read by any reader of ParaView",
                           "Convert it first, or choose another file");
        }
        group = factory->GetReaderGroup();
        reader = factory->GetReaderName();
    }
    close_file();
    const QScopedValueRollback own_filters(opening_, true);
    source_ = builder->createReader(qs(group), qs(reader), {file}, server);
    if (!source_) return problem(" cannot be opened", "Choose another file");
    source_->rename(name);
    source_->updatePipeline();
    const auto* facts = source_->getOutputPort(0)->getDataInformation();
    if (!facts || facts->GetNumberOfPoints() == 0) {
        close_file();
        return problem(" holds nothing that can be shown. It may be damaged",
                       "Run the study again, or choose another file");
    }
    file_ = file;
    read_fields();
    pqPipelineSource* last = source_;
    if (!movement_.empty()) {
        moved_ = builder->createFilter("filters", "WarpVector", source_);
        moved_->rename(tr("Moved shape"));
        vtkSMPropertyHelper(moved_->getProxy(), "SelectInputVectors")
            .SetInputArrayToProcess(vtkDataObject::POINT, movement_.c_str());
        moved_->getProxy()->UpdateVTKObjects();
        last = moved_;
    }
    shown_ = builder->createFilter("filters", "Calculator", last);
    shown_->rename(tr("Shown value"));
    for (auto* one : {source_.data(), moved_.data(), shown_.data()}) {
        if (one) one->setModifiedState(pqProxy::UNMODIFIED);
    }
    drawing_ = builder->createDataRepresentation(shown_->getOutputPort(0), view_);
    if (!drawing_) return problem(" cannot be drawn", "Choose another file");
    auto* look = drawing_->getProxy();
    set_text(look, "Representation", "Surface");
    set_number(look, "Specular", 0.15);
    look->UpdateVTKObjects();
    pqActiveObjects::instance().setActiveSource(shown_);
    // The value most people look for first: the stress that sums up all directions, else the first one.
    int first = 0;
    for (std::size_t i = 0; i < fields_.size(); ++i) {
        if (fields_[i].array.starts_with("von Mises")) first = static_cast<int>(i);
    }
    if (!fields_.empty()) draw_field(first, 0);
    look_from(Direction::kCorner);
    return std::nullopt;
}

void ResultsView::close_file() {
    auto* builder = pqApplicationCore::instance()->getObjectBuilder();
    // Filters that the user added hang on ours, so everything goes, from the ends of the chain.
    if (source_) {
        for (bool again = true; again && source_;) {
            pqPipelineSource* end = source_;
            while (!end->getAllConsumers().isEmpty()) end = end->getAllConsumers().first();
            again = end != source_;
            builder->destroy(end);
        }
    }
    file_.clear();
    fields_.clear();
    movement_.clear();
    range_text_.clear();
    if (view_) view_->render();
}

/// The moment that the view shows. Without it, ParaView would take the first one.
double ResultsView::shown_time() {
    auto* scene = pqPVApplicationCore::instance()->animationManager()->getActiveScene();
    return scene ? scene->getAnimationTime() : 0.0;
}

void ResultsView::read_fields() {
    fields_.clear();
    movement_.clear();
    auto* facts = source_->getOutputPort(0)->getDataInformation();
    for (const bool on_points : {true, false}) {
        auto* arrays = on_points ? facts->GetPointDataInformation() : facts->GetCellDataInformation();
        for (int i = 0; i < arrays->GetNumberOfArrays(); ++i) {
            const auto* array = arrays->GetArrayInformation(i);
            const auto field = describe_field(array->GetName(), array->GetNumberOfComponents(), on_points);
            if (on_points && field.width == 3 && field.unit == "m" && movement_.empty())
                movement_ = field.array;
            fields_.push_back(field);
        }
    }
}

void ResultsView::draw_field(int number, int part) {
    if (!shown_ || !drawing_ || number < 0 || number >= static_cast<int>(fields_.size())) return;
    const ResultField& field = fields_[static_cast<std::size_t>(number)];
    const int kind = field.on_points ? vtkDataObject::POINT : vtkDataObject::CELL;
    auto* reader = vtkSMSourceProxy::SafeDownCast(source_->getProxy());
    reader->UpdatePipeline(shown_time());
    auto* facts = source_->getOutputPort(0)->getDataInformation();
    const auto* array = facts->GetArrayInformation(field.array.c_str(), kind);
    if (times().size() > 1) {  // one range of colours for all moments, so that they can be compared
        auto* all = reader->GetOutputPort(0u)->GetTemporalDataInformation();
        if (const auto* found = all->GetArrayInformation(field.array.c_str(), kind)) array = found;
    }
    if (!array) return;
    // For three numbers, part 0 is the overall size, so the others move up by one.
    const int component = field.width == 1 ? 0 : field.width == 3 ? part - 1 : part;
    const double* range = array->GetComponentRange(component);
    const double largest = std::max(std::abs(range[0]), std::abs(range[1]));
    const auto unit = unit_for(field.unit, largest);

    std::string value = '"' + field.array + '"';
    QString title = field.label;
    if (field.width == 3 && part == 0) {
        value = "mag(" + value + ")";
    } else if (field.width > 1) {
        value = '"' + field.array + "_" + field.parts[static_cast<std::size_t>(part)].toStdString() + '"';
        title += " " + field.parts[static_cast<std::size_t>(part)];
    }
    if (!unit.text.empty()) title += " (" + qs(unit.text) + ")";
    auto* calculator = shown_->getProxy();
    set_whole(calculator, "AttributeType", kind);
    set_text(calculator, "Function", value + "*" + QString::number(unit.factor, 'g', 12).toStdString());
    set_text(calculator, "ResultArrayName", title.toStdString());
    calculator->UpdateVTKObjects();
    vtkSMSourceProxy::SafeDownCast(calculator)->UpdatePipeline(shown_time());

    auto* look = drawing_->getProxy();
    vtkSMColorMapEditorHelper::SetScalarColoring(look, title.toUtf8().constData(), kind);
    auto* map = vtkSMColorMapEditorHelper::GetLookupTable(look);
    vtkSMTransferFunctionProxy::ApplyPreset(map, preset_.toUtf8().constData(), true);
    double low = range[0] * unit.factor;
    double high = range[1] * unit.factor;
    if (high - low <= kMostlyFlat) high = low + std::max(std::abs(low) * 1e-3, 1e-12);
    vtkSMTransferFunctionProxy::RescaleTransferFunction(map, low, high);
    range_text_ = tr("%1 to %2 %3").arg(low, 0, 'g', 4).arg(high, 0, 'g', 4).arg(qs(unit.text)).trimmed();
    update_legend(title);
    view_->render();
}

void ResultsView::update_legend(const QString& title) {
    auto* look = drawing_->getProxy();
    auto* place = view_->getProxy();
    vtkNew<vtkSMTransferFunctionManager> legends;
    legends->UpdateScalarBars(place, vtkSMTransferFunctionManager::HIDE_UNUSED_SCALAR_BARS);
    vtkSMColorMapEditorHelper::SetScalarBarVisibility(look, place, true);
    auto* map = vtkSMColorMapEditorHelper::GetLookupTable(look);
    auto* bar = vtkSMTransferFunctionProxy::FindScalarBarRepresentation(map, place);
    if (!bar) return;
    set_text(bar, "Title", title.toStdString());
    set_text(bar, "ComponentTitle", "");
    set_text(bar, "WindowLocation", "Any Location");
    const double corner[2] = {0.86, 0.22};
    vtkSMPropertyHelper(bar, "Position").Set(corner, 2);
    set_whole(bar, "AutoOrient", 0);
    set_text(bar, "Orientation", "Vertical");
    set_number(bar, "ScalarBarLength", 0.56);
    set_whole(bar, "ScalarBarThickness", 18);
    set_whole(bar, "HorizontalTitle", 1);
    set_whole(bar, "AutomaticLabelFormat", 0);
    for (const char* name : {"LabelFormat", "RangeLabelFormat"}) set_text(bar, name, "{:.3g}");
    for (const char* name : {"TitleFontSize", "LabelFontSize"}) set_whole(bar, name, scaled(13));
    for (const char* name : {"TitleColor", "LabelColor", "ScalarBarOutlineColor"})
        set_colour(bar, name, colours().text);
    bar->UpdateVTKObjects();
}

void ResultsView::set_colours(const QString& preset) {
    preset_ = preset;
    if (!drawing_) return;
    auto* map = vtkSMColorMapEditorHelper::GetLookupTable(drawing_->getProxy());
    if (map) vtkSMTransferFunctionProxy::ApplyPreset(map, preset.toUtf8().constData(), true);
    view_->render();
}

void ResultsView::set_deform(double factor) {
    if (!moved_) return;
    set_number(moved_->getProxy(), "ScaleFactor", factor);
    moved_->getProxy()->UpdateVTKObjects();
    view_->render();
}

void ResultsView::set_style(ViewStyle style) {
    if (!drawing_) return;
    auto* look = drawing_->getProxy();
    set_text(look, "Representation",
             style == ViewStyle::kWireframe  ? "Wireframe"
             : style == ViewStyle::kWithMesh ? "Surface With Edges"
                                             : "Surface");
    set_number(look, "Opacity", style == ViewStyle::kSeeThrough ? 0.4 : 1.0);
    look->UpdateVTKObjects();
    view_->render();
}

QList<double> ResultsView::times() const {
    auto* server = pqActiveObjects::instance().activeServer();
    return server && source_ ? server->getTimeKeeper()->getTimeSteps() : QList<double>();
}

void ResultsView::set_time(double time) {
    if (auto* scene = pqPVApplicationCore::instance()->animationManager()->getActiveScene())
        scene->setAnimationTime(time);
}

void ResultsView::fill_filters(QMenu& menu, QMainWindow* window) {
    pqParaViewMenuBuilders::buildFiltersMenu(menu, window, false, false);
    pqApplicationCore::instance()->loadConfiguration(":/paraview/ParaViewFilters.xml");  // fills the new menu
}

bool ResultsView::apply_filter(const QString& name) {
    pqPipelineSource* from = pqActiveObjects::instance().activeSource();
    if (!from) from = shown_;
    if (!from) return false;
    auto* builder = pqApplicationCore::instance()->getObjectBuilder();
    pqPipelineSource* filter = builder->createFilter("filters", name, from);
    if (!filter) return false;
    filter->setModifiedState(pqProxy::UNMODIFIED);
    builder->createDataRepresentation(filter->getOutputPort(0), view_);
    pqActiveObjects::instance().setActiveSource(filter);
    view_->render();
    return true;
}

void ResultsView::fit() {
    if (!view_) return;
    view_->resetDisplay();
    view_->render();
}

void ResultsView::look_from(Direction direction) {
    if (!view_) return;
    constexpr std::array<std::array<double, 3>, 7> kLook{
        {{0, 1, 0}, {0, -1, 0}, {-1, 0, 0}, {1, 0, 0}, {0, 0, -1}, {0, 0, 1}, {0.45, 1, -0.25}}};
    const auto& look = kLook[static_cast<std::size_t>(direction)];
    const bool steep = direction == Direction::kTop || direction == Direction::kBottom;
    view_->resetViewDirection(look[0], look[1], look[2], 0, steep ? 1 : 0, steep ? 0 : 1);
    view_->render();
}

void ResultsView::restyle() {
    if (!view_) return;
    auto* look = view_->getProxy();
    set_whole(look, "UseColorPaletteForBackground", 0);
    set_text(look, "BackgroundColorMode", "Gradient");
    set_colour(look, "Background", colours().ground);
    set_colour(look, "Background2", colours().sky);
    set_colour(look, "OrientationAxesLabelColor", colours().text);
    set_whole(look, "CenterAxesVisibility", 0);
    look->UpdateVTKObjects();
    if (drawing_) {
        auto* map = vtkSMColorMapEditorHelper::GetLookupTable(drawing_->getProxy());
        if (auto* bar = map ? vtkSMTransferFunctionProxy::FindScalarBarRepresentation(map, look) : nullptr) {
            for (const char* name : {"TitleColor", "LabelColor", "ScalarBarOutlineColor"}) {
                set_colour(bar, name, colours().text);
            }
            bar->UpdateVTKObjects();
        }
    }
    view_->render();
}

bool ResultsView::save_picture(const QString& file, QSize size) {
    if (!view_) return false;
    const QSize pixels = size.isValid() ? size : view_->widget()->size();
    auto* manager = vtkSMProxyManager::GetProxyManager()->GetActiveSessionProxyManager();
    const auto saver = vtkSmartPointer<vtkSMProxy>::Take(manager->NewProxy("misc", "SaveScreenshot"));
    auto* save = vtkSMSaveScreenshotProxy::SafeDownCast(saver);
    if (!save) return false;
    vtkNew<vtkSMParaViewPipelineController> controller;
    controller->PreInitializeProxy(save);
    vtkSMPropertyHelper(save, "View").Set(view_->getProxy());
    controller->PostInitializeProxy(save);
    const int across[2] = {pixels.width(), pixels.height()};
    vtkSMPropertyHelper(save, "ImageResolution").Set(across, 2);
    save->UpdateDefaultsAndVisibilities(file.toUtf8().constData());
    save->UpdateVTKObjects();
    return save->WriteImage(file.toUtf8().constData());
}

std::optional<Problem> ResultsView::export_table(const QString& file) {
    pqPipelineSource* from = pqActiveObjects::instance().activeSource();
    if (!from) from = shown_;
    if (!from)
        return Problem{"E-NOTFOUND", tr("No result is open").toStdString(),
                       tr("Open a run first").toStdString()};
    vtkSMSourceProxy::SafeDownCast(from->getProxy())->UpdatePipeline(shown_time());
    auto* factory = vtkSMProxyManager::GetProxyManager()->GetWriterFactory();
    factory->UpdateAvailableWriters();  // else it knows none until some other part has asked
    const auto made = vtkSmartPointer<vtkSMProxy>::Take(factory->CreateWriter(
        file.toUtf8().constData(), vtkSMSourceProxy::SafeDownCast(from->getProxy()), 0));
    auto* writer = vtkSMSourceProxy::SafeDownCast(made);
    if (writer) {
        // A table has either points or elements. Elements only when nothing is known on points
        const bool on_points = fields_.empty() || std::ranges::any_of(fields_, &ResultField::on_points);
        if (writer->GetProperty("FieldAssociation")) set_whole(writer, "FieldAssociation", on_points ? 0 : 1);
        writer->UpdateVTKObjects();
        writer->UpdatePipeline(shown_time());
    }
    if (!QFileInfo::exists(file)) {
        return Problem{
            "E-DISK", tr("%1 cannot be written").arg(file).toStdString(),
            tr("Choose a name that ends with .csv, in a folder that you may change").toStdString()};
    }
    return std::nullopt;
}

}  // namespace matrix::desktop
