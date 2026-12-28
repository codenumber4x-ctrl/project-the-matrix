#include <BRepBndLib.hxx>
#include <BRepMesh_IncrementalMesh.hxx>
#include <BRepTools.hxx>
#include <BRep_Builder.hxx>
#include <BRep_Tool.hxx>
#include <Bnd_Box.hxx>
#include <IGESCAFControl_Reader.hxx>
#include <Poly_Triangulation.hxx>
#include <STEPCAFControl_Reader.hxx>
#include <Standard_Failure.hxx>
#include <TCollection_AsciiString.hxx>
#include <TDataStd_Name.hxx>
#include <TDocStd_Document.hxx>
#include <TopExp_Explorer.hxx>
#include <TopoDS.hxx>
#include <XCAFDoc_DocumentTool.hxx>
#include <XCAFDoc_ShapeTool.hxx>
#include <format>

#include "adapters/opencascade/cad.hpp"
#include "core/geometry/formats/text.hpp"
#include "core/geometry/formats/welder.hpp"
#include "core/geometry/import/unit.hpp"
#include "core/geometry/repair/fix.hpp"

namespace matrix::opencascade {
namespace {

using geometry::Imported;
using geometry::Surface;

constexpr double kMillimetre = 1e-3;  // Open CASCADE changes all files to mm

struct Body {
    std::string name;
    TopoDS_Shape shape;
};

std::string name_of(const TDF_Label& label) {
    occ::handle<TDataStd_Name> name;
    if (!label.FindAttribute(TDataStd_Name::GetID(), name)) return {};
    return TCollection_AsciiString(name->Get()).ToCString();
}

/// Follows an assembly down to its shapes. Places add up on the way.
void collect(const TDF_Label& label, const TopLoc_Location& place, const std::string& name,
             std::vector<Body>& bodies) {
    if (XCAFDoc_ShapeTool::IsReference(label)) {
        TDF_Label shape;
        XCAFDoc_ShapeTool::GetReferredShape(label, shape);
        const auto own = name_of(shape);
        collect(shape, place * XCAFDoc_ShapeTool::GetLocation(label), own.empty() ? name_of(label) : own,
                bodies);
        return;
    }
    if (XCAFDoc_ShapeTool::IsAssembly(label)) {
        NCollection_Sequence<TDF_Label> parts;
        XCAFDoc_ShapeTool::GetComponents(label, parts);
        for (const auto& part : parts) collect(part, place, name, bodies);
        return;
    }
    bodies.push_back({name, XCAFDoc_ShapeTool::GetShape(label).Moved(place)});
}

template <class Reader>
std::optional<std::vector<Body>> read_with_names(Reader& reader, const std::filesystem::path& path) {
    if (reader.ReadFile(path.c_str()) != IFSelect_RetDone) return std::nullopt;
    const occ::handle<TDocStd_Document> document = new TDocStd_Document("BinXCAF");
    reader.SetNameMode(true);
    if (!reader.Transfer(document)) return std::nullopt;
    NCollection_Sequence<TDF_Label> shapes;
    XCAFDoc_DocumentTool::ShapeTool(document->Main())->GetFreeShapes(shapes);
    std::vector<Body> bodies;
    for (const auto& shape : shapes) collect(shape, TopLoc_Location(), name_of(shape), bodies);
    return bodies;
}

/// A shape with several solids becomes several bodies.
std::vector<Body> split(const std::vector<Body>& bodies) {
    std::vector<Body> result;
    for (const auto& body : bodies) {
        std::vector<TopoDS_Shape> solids;
        for (TopExp_Explorer solid(body.shape, TopAbs_SOLID); solid.More(); solid.Next()) {
            solids.push_back(solid.Current());
        }
        if (solids.size() < 2) {
            result.push_back(body);
            continue;
        }
        for (std::size_t i = 0; i < solids.size(); ++i) {
            result.push_back({body.name.empty() ? "" : std::format("{} {}", body.name, i + 1), solids[i]});
        }
    }
    return result;
}

double size_of(const TopoDS_Shape& shape) {
    Bnd_Box box;
    BRepBndLib::Add(shape, box);
    return box.IsVoid() ? 0.0 : std::sqrt(box.SquareExtent());
}

/// Triangles in the unit of the shape. Gives the number of faces that Open CASCADE could not cut.
std::size_t add_triangles(const TopoDS_Shape& shape, double fineness, Surface& surface) {
    constexpr double most_turn_rad = 0.35;  // between neighbours, so that small round faces stay round
    const BRepMesh_IncrementalMesh cut(shape, fineness, false, most_turn_rad);
    geometry::formats::Welder welder;
    std::size_t failed = 0;
    for (TopExp_Explorer next(shape, TopAbs_FACE); next.More(); next.Next()) {
        const auto& face = TopoDS::Face(next.Current());
        TopLoc_Location place;
        const auto& triangles = BRep_Tool::Triangulation(face, place);
        if (triangles.IsNull()) {
            ++failed;
            continue;
        }
        std::vector<std::int32_t> corners;
        for (int i = 1; i <= triangles->NbNodes(); ++i) {
            const gp_Pnt p = triangles->Node(i).Transformed(place.Transformation());
            corners.push_back(welder.add({{p.X(), p.Y(), p.Z()}}));
        }
        for (int i = 1; i <= triangles->NbTriangles(); ++i) {
            int a = 0, b = 0, c = 0;
            triangles->Triangle(i).Get(a, b, c);
            if (face.Orientation() == TopAbs_REVERSED) std::swap(b, c);
            const auto corner = [&](int n) { return corners[static_cast<std::size_t>(n - 1)]; };
            surface.triangles.push_back({corner(a), corner(b), corner(c)});
        }
    }
    surface.points = welder.take();
    // Two faces give the same place on a shared edge up to rounding.
    if (geometry::find_problems(surface).open_edges > 0) geometry::join_points(surface, fineness / 100.0);
    std::erase_if(surface.triangles,
                  [](const auto& t) { return t[0] == t[1] || t[1] == t[2] || t[2] == t[0]; });
    return failed;
}

Outcome<Imported> read_file(const std::filesystem::path& path, const geometry::ImportOptions& options) {
    const auto file = path.filename().string();
    const auto ending = geometry::formats::ending_of(path);
    const auto damaged = geometry::formats::damaged(file, "Open CASCADE finds no shape in it");
    Imported result;
    std::vector<Body> bodies;
    double metres = kMillimetre;
    if (ending == ".brep") {
        const auto unit = geometry::unit_of({}, file, options.unit);
        if (!unit) return unit.problem();
        metres = unit.value().factor;
        result.format = "BREP";
        result.unit = unit.value().text;
        TopoDS_Shape shape;
        if (!BRepTools::Read(shape, path.c_str(), BRep_Builder()) || shape.IsNull()) return damaged;
        bodies.push_back({"", shape});
    } else {
        if (options.unit) {
            return Problem{"E-UNIT", std::format("{} says its unit itself", file), "Leave the unit out"};
        }
        std::optional<std::vector<Body>> found;
        if (ending == ".igs" || ending == ".iges") {
            IGESCAFControl_Reader reader;
            found = read_with_names(reader, path);
            result.format = "IGES";
            result.unit = "as stated in the file";
        } else {
            STEPCAFControl_Reader reader;
            found = read_with_names(reader, path);
            result.format = "STEP";
            NCollection_Sequence<TCollection_AsciiString> lengths, angles, solid_angles;
            if (found) reader.ChangeReader().FileUnits(lengths, angles, solid_angles);
            result.unit = lengths.IsEmpty() ? "as stated in the file" : lengths.First().ToCString();
        }
        if (!found || found->empty()) return damaged;
        bodies = std::move(*found);
    }
    std::size_t failed = 0;
    for (const auto& body : split(bodies)) {
        const double size = size_of(body.shape);
        if (!(size > 0.0)) continue;
        geometry::ImportedPart part{.name = body.name, .surface = {}};
        const double fineness = options.fineness_m > 0.0 ? options.fineness_m / metres : size / 2000.0;
        failed += add_triangles(body.shape, fineness, part.surface);
        for (auto& p : part.surface.points) p = metres * p;
        if (!part.surface.triangles.empty()) result.parts.push_back(std::move(part));
    }
    if (result.parts.empty()) return damaged;
    if (failed > 0) {
        result.warnings.push_back(
            {"E-SHAPE", std::format("{} faces of {} could not be cut into triangles", failed, file),
             "Look at the holes, and repair the shape in the CAD program"});
    }
    return result;
}

}  // namespace

Outcome<Imported> read(const std::filesystem::path& path, const geometry::ImportOptions& options) {
    if (std::error_code ignored; !std::filesystem::is_regular_file(path, ignored)) {
        return Problem{"E-READ", std::format("{} cannot be opened", path.string()),
                       "Check the name and the folder"};
    }
    try {
        return read_file(path, options);
    } catch (const std::exception& error) {  // also all of Open CASCADE's own
        return geometry::formats::damaged(path.filename().string(),
                                          std::format("Open CASCADE says \"{}\"", error.what()));
    }
}

}  // namespace matrix::opencascade
