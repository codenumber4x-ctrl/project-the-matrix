#include "apps/desktop/view/load_shapes.hpp"

#include <vtkCellArray.h>
#include <vtkPointData.h>
#include <vtkPoints.h>
#include <vtkPolyDataNormals.h>
#include <vtkQuadricClustering.h>

#include <algorithm>
#include <array>
#include <functional>
#include <unordered_map>

#include "core/geometry/import/surface.hpp"
#include "core/geometry/mesh/store.hpp"
#include "core/units/quantity.hpp"

namespace matrix::desktop {

namespace {

constexpr int kRoughCells = 14;             // boxes along each side of a part. Enough to know it while it turns
constexpr vtkIdType kSmallEnough = 600;     // triangles that need no rough version
constexpr double kSharpEdge = 45.0;         // degrees. Flatter edges look round

vtkSmartPointer<vtkPolyData> as_drawing(const std::vector<geometry::Point>& points,
                                        const std::vector<geometry::Triangle>& triangles) {
    vtkNew<vtkPoints> places;
    places->SetDataTypeToFloat();
    places->SetNumberOfPoints(static_cast<vtkIdType>(points.size()));
    for (std::size_t i = 0; i < points.size(); ++i) places->SetPoint(static_cast<vtkIdType>(i), points[i].data());
    vtkNew<vtkCellArray> cells;
    cells->AllocateExact(static_cast<vtkIdType>(triangles.size()), static_cast<vtkIdType>(3 * triangles.size()));
    for (const auto& corners : triangles) {
        const std::array<vtkIdType, 3> three{corners[0], corners[1], corners[2]};
        cells->InsertNextCell(3, three.data());
    }
    auto drawing = vtkSmartPointer<vtkPolyData>::New();
    drawing->SetPoints(places);
    drawing->SetPolys(cells);
    return drawing;
}

/// The outer triangles: those that belong to one element only.
std::vector<geometry::Triangle> skin_of(const geometry::Mesh& mesh) {
    struct Hash {
        std::size_t operator()(const geometry::Triangle& t) const {
            return static_cast<std::size_t>(t[0]) * 73856093U ^ static_cast<std::size_t>(t[1]) * 19349663U ^
                   static_cast<std::size_t>(t[2]) * 83492791U;
        }
    };
    std::unordered_map<geometry::Triangle, geometry::Triangle, Hash> single;
    single.reserve(mesh.tets.size() * 2);
    // Each side, seen from outside, with the numbering of geometry::Mesh.
    constexpr std::array<std::array<std::size_t, 3>, 4> kSides{{{0, 2, 1}, {0, 1, 3}, {1, 2, 3}, {2, 0, 3}}};
    for (const auto& tet : mesh.tets) {
        for (const auto& side : kSides) {
            const geometry::Triangle face{tet[side[0]], tet[side[1]], tet[side[2]]};
            geometry::Triangle key = face;
            std::sort(key.begin(), key.end());
            const auto [place, first] = single.try_emplace(key, face);
            if (!first) single.erase(place);
        }
    }
    std::vector<geometry::Triangle> skin;
    skin.reserve(single.size());
    for (const auto& [key, face] : single) skin.push_back(face);
    return skin;
}

vtkSmartPointer<vtkPolyData> smooth(const vtkSmartPointer<vtkPolyData>& drawing) {
    vtkNew<vtkPolyDataNormals> normals;
    normals->SetInputData(drawing);
    normals->SetFeatureAngle(kSharpEdge);
    normals->ConsistencyOff();
    normals->Update();
    vtkSmartPointer<vtkPolyData> result = normals->GetOutput();
    return result;
}

vtkSmartPointer<vtkPolyData> rough(const vtkSmartPointer<vtkPolyData>& drawing) {
    if (drawing->GetNumberOfPolys() < kSmallEnough) return drawing;
    vtkNew<vtkQuadricClustering> fewer;
    fewer->SetInputData(drawing);
    fewer->SetNumberOfDivisions(kRoughCells, kRoughCells, kRoughCells);
    fewer->Update();
    return smooth(fewer->GetOutput());
}

}  // namespace

Outcome<vtkSmartPointer<vtkPolyData>> read_shape(const std::filesystem::path& file, const std::string& unit) {
    const auto read = units::parse_unit(unit);
    if (!read) return read.problem();
    if (file.extension() == ".msh") {
        const auto mesh = geometry::read_mesh(file, read.value());
        if (!mesh) return mesh.problem();
        return smooth(as_drawing(mesh.value().points, skin_of(mesh.value())));
    }
    const auto surface = geometry::read_surface(file, read.value());
    if (!surface) return surface.problem();
    return smooth(as_drawing(surface.value().points, surface.value().triangles));
}

std::string tissue_of(const Item& item) {
    const auto text = [&](const char* key) {
        return item.settings.contains(key) && item.settings[key].is_string() ? item.settings[key].get<std::string>()
                                                                            : std::string();
    };
    for (const char* key : {"tissue", "kind"}) {
        if (const auto word = text(key); !word.empty()) return word;
    }
    return item.tags.empty() ? std::string() : item.tags.front();
}

QColor colour_of(const Item& item) {
    // Neighbours get slightly different shades, always the same ones for the same name.
    const auto shade = static_cast<int>(std::hash<std::string>{}(item.name) % 21) - 10;
    const std::string tissue = tissue_of(item);
    if (tissue == "bone") return QColor::fromHsv(42, 38 + shade / 2, 226 + shade);
    if (tissue == "muscle") return QColor::fromHsv(4 + (shade + 10) / 3, 160 + shade, 196 + 2 * shade);
    if (tissue == "tendon" || tissue == "ligament") return QColor::fromHsv(48, 20, 236 + shade);
    if (tissue == "cartilage") return QColor::fromHsv(195, 40, 220 + shade);
    if (tissue == "skin") return QColor::fromHsv(22, 90, 224 + shade);
    return QColor::fromHsv(208 + shade, 46, 186 + shade);
}

ShapeFile shape_file_of(const Item& item, const std::filesystem::path& project) {
    const auto text = [&](const char* key) {
        return item.settings.contains(key) && item.settings[key].is_string() ? item.settings[key].get<std::string>()
                                                                            : std::string();
    };
    std::string file = text("surface");
    std::string unit = "m";
    if (file.empty()) {
        file = item.file;
        for (const char* key : {"units", "unit"}) {
            if (const auto word = text(key); !word.empty()) unit = word;
        }
    }
    if (file.empty()) return {};
    return {project / file, unit};
}

ShapeLoader::~ShapeLoader() { stop(); }

void ShapeLoader::stop() {
    ++round_;
    for (auto& thread : threads_) thread.join();
    threads_.clear();
    left_ = 0;
}

void ShapeLoader::load(std::vector<Item> items, std::filesystem::path project) {
    stop();
    items_ = std::move(items);
    project_ = std::move(project);
    next_ = 0;
    left_ = static_cast<int>(items_.size());
    if (items_.empty()) return;
    const unsigned count = std::min(std::max(1U, std::thread::hardware_concurrency() / 2), 4U);
    for (unsigned i = 0; i < count; ++i) threads_.emplace_back(&ShapeLoader::work, this, round_.load());
}

void ShapeLoader::work(int round) {
    for (std::size_t i = next_++; i < items_.size() && round == round_; i = next_++) {
        const Item& item = items_[i];
        Shape shape{item.id, item.name, item.kind, nullptr, nullptr, colour_of(item), {}};
        const auto file = shape_file_of(item, project_);
        const auto read = read_shape(file.path, file.unit);
        if (read) {
            shape.fine = read.value();
            shape.rough = rough(shape.fine);
        } else {
            shape.problem = read.problem().text;
        }
        const std::lock_guard lock(guard_);
        done_.push_back(std::move(shape));
        --left_;
        if (told_) continue;
        told_ = true;
        QMetaObject::invokeMethod(this, &ShapeLoader::loaded, Qt::QueuedConnection);
    }
}

std::vector<Shape> ShapeLoader::take() {
    std::vector<Shape> ready;
    {
        const std::lock_guard lock(guard_);
        ready.swap(done_);
        told_ = false;
    }
    emit progress(static_cast<int>(items_.size()) - left_, static_cast<int>(items_.size()));
    return ready;
}

}  // namespace matrix::desktop
