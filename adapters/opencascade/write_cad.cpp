#include <BRepBuilderAPI_MakeEdge.hxx>
#include <BRepTools.hxx>
#include <BRep_Builder.hxx>
#include <Geom_Plane.hxx>
#include <IGESControl_Controller.hxx>
#include <IGESControl_Writer.hxx>
#include <Interface_Static.hxx>
#include <STEPControl_Writer.hxx>
#include <Standard_Failure.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Edge.hxx>
#include <TopoDS_Shell.hxx>
#include <TopoDS_Solid.hxx>
#include <TopoDS_Vertex.hxx>
#include <TopoDS_Wire.hxx>
#include <format>
#include <map>

#include "adapters/opencascade/cad.hpp"
#include "core/geometry/formats/text.hpp"
#include "core/geometry/repair/find.hpp"

namespace matrix::opencascade {
namespace {

constexpr double kPerMetre = 1e3;
constexpr std::size_t kMostFaces = 100'000;  // about 1 kB each, and other programs become slow long before

/// Neighbours share their edges and points, so nothing has to be sewn together.
TopoDS_Shape faceted(const geometry::Surface& surface, bool closed) {
    const BRep_Builder builder;
    std::vector<TopoDS_Vertex> corners(surface.points.size());
    std::vector<gp_Pnt> places;
    for (std::size_t i = 0; i < corners.size(); ++i) {
        const auto& p = surface.points[i];
        places.emplace_back(kPerMetre * p[0], kPerMetre * p[1], kPerMetre * p[2]);
        builder.MakeVertex(corners[i], places[i], Precision::Confusion());
    }
    std::map<std::pair<std::int32_t, std::int32_t>, TopoDS_Edge> edges;
    TopoDS_Shell shell;
    builder.MakeShell(shell);
    for (const auto& t : surface.triangles) {
        const auto place = [&](std::size_t c) { return places[static_cast<std::size_t>(t[c])]; };
        const gp_Vec normal = gp_Vec(place(0), place(1)).Crossed(gp_Vec(place(0), place(2)));
        TopoDS_Wire rim;
        builder.MakeWire(rim);
        for (std::size_t c = 0; c < 3; ++c) {
            const auto from = t[c], to = t[(c + 1) % 3];
            const auto key = std::minmax(from, to);
            auto& edge = edges[key];
            if (edge.IsNull()) {
                edge = BRepBuilderAPI_MakeEdge(corners[static_cast<std::size_t>(key.first)],
                                               corners[static_cast<std::size_t>(key.second)]);
            }
            builder.Add(rim, edge.Oriented(from < to ? TopAbs_FORWARD : TopAbs_REVERSED));
        }
        rim.Closed(true);
        TopoDS_Face face;
        builder.MakeFace(face, new Geom_Plane(place(0), gp_Dir(normal)), Precision::Confusion());
        builder.Add(face, rim);
        builder.Add(shell, face);
    }
    shell.Closed(closed);
    if (!closed) return shell;
    TopoDS_Solid solid;
    builder.MakeSolid(solid);
    builder.Add(solid, shell);
    return solid;
}

}  // namespace

Outcome<files::Written> write(const std::filesystem::path& path, const geometry::Surface& surface,
                              const std::string& name) {
    const auto report = geometry::find_problems(surface);
    const auto file = path.filename().string();
    if (surface.triangles.size() > kMostFaces) {
        return Problem{"E-EXPORT",
                       std::format("{} faces are too many for a CAD file", surface.triangles.size()),
                       "Use .stl, .obj, or .ply"};
    }
    if (report.flat_triangles > 0) {
        return Problem{
            "E-SHAPE",
            std::format("{} triangles have no area, so they cannot be faces", report.flat_triangles),
            "Repair the shape first"};
    }
    const Problem failed{"E-EXPORT", std::format("Open CASCADE could not write {}", file),
                         "Check the folder, or choose another format"};
    // It writes beside the file first, so that a crash leaves no half file.
    auto beside = path;
    beside += ".part";
    try {
        const auto shape = faceted(surface, report.closed());
        bool good = false;
        const auto ending = geometry::formats::ending_of(path);
        if (ending == ".brep") {
            good = BRepTools::Write(shape, beside.c_str());
        } else if (ending == ".iges" || ending == ".igs") {
            IGESControl_Controller::Init();
            IGESControl_Writer writer("MM", 1);  // 1: with solids, not only loose faces
            good = writer.AddShape(shape) && writer.Write(beside.c_str());
        } else {
            STEPControl_Writer writer;
            Interface_Static::SetCVal("write.step.unit", "MM");
            Interface_Static::SetCVal("write.step.product.name", name.c_str());
            good = writer.Transfer(shape, STEPControl_AsIs) == IFSelect_RetDone &&
                   writer.Write(beside.c_str()) == IFSelect_RetDone;
        }
        std::error_code error;
        if (good) std::filesystem::rename(beside, path, error);
        if (good && !error) return files::Written{};
    } catch (const std::exception&) {  // also all of Open CASCADE's own
    }
    std::error_code ignored;
    std::filesystem::remove(beside, ignored);
    return failed;
}

}  // namespace matrix::opencascade
