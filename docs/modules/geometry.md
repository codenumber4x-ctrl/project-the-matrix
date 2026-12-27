<!-- Written by build_modules.py from source/. Change the source, not this page. -->

# Geometry and mesh worker

Separate, so a crash in a file reader does not close the window.

| | |
|---|---|
| Runs | As its own process, `matrix-geometry` |
| Folder | `core/geometry/` |
| Written in | C++20 |
| Modules | 11 |
| Functions | 55 |

(worker)=
## Worker: `worker`

Takes one job at a time, within limits of memory and time. Works with or without a project.

**Files:** `worker_main.cpp`  
**For:** {need}`REQ-IMP-003`, {need}`REQ-OUT-004`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `serve_jobs(channel: Channel) -> None` | Waits for import, repair, and mesh jobs | [`importers.import_file`](geometry.md#importers), [`repair.repair_shape`](geometry.md#repair), [`meshing.make_mesh`](geometry.md#meshing), [`exporters.export_file`](geometry.md#exporters), [`single_file.mesh_file`](geometry.md#single-file) | E-MEMORY |
| `report_progress(done: float, text: str) -> None` | Progress for the window |  |  |

**Used by:** [geometry_link](core.md#geometry-link), [importers](geometry.md#importers), [meshing](geometry.md#meshing)

(importers)=
## Importers: `importers`

One reader for each kind of file. The original is kept unchanged.

**Files:** `import/import.cpp`, `import/cad.cpp`, `import/surface.cpp`, `import/robot.cpp`, `import/scene.cpp`, `import/results.cpp`  
**For:** {need}`REQ-IMP-001`, {need}`REQ-IMP-002`, {need}`REQ-IMP-003`, {need}`REQ-IMP-004`, {need}`REQ-IMP-005`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `import_file(path: Path, kind: ImportKind, options: ImportOptions) -> ImportReport` | Copies the original, finds the kind, calls its reader | [`files.fingerprint`](core.md#files), [`importers.read_cad`](geometry.md#importers), [`importers.read_surface`](geometry.md#importers), [`importers.read_robot`](geometry.md#importers), [`importers.read_scene`](geometry.md#importers), [`importers.read_through_blender`](geometry.md#importers), [`importers.read_results_file`](geometry.md#importers), [`mesh_input.read_mesh`](geometry.md#mesh-input), [`importers.report_import`](geometry.md#importers), [`worker.report_progress`](geometry.md#worker), [`importers.read_motion`](geometry.md#importers) | E-READ, E-UNIT |
| `read_cad(path: Path) -> list[Part]` | STEP, IGES, BREP: exact shapes, names, colours, assembly |  | E-READ |
| `read_surface(path: Path, unit: Unit) -> list[Part]` | STL, OBJ, PLY, 3MF: triangles and textures |  | E-READ, E-UNIT |
| `read_robot(path: Path) -> Robot` | URDF: links, joints, limits, masses, shapes | [`importers.read_surface`](geometry.md#importers), [`importers.read_scene`](geometry.md#importers) | E-READ |
| `read_scene(path: Path) -> SceneData` | OpenUSD, glTF, FBX, COLLADA: objects, lights, cameras, looks | [`environment.find_gaps`](geometry.md#environment), [`scene.add_layer`](core.md#scene) | E-READ |
| `read_through_blender(path: Path) -> SceneData` | .blend and Alembic, changed to OpenUSD first | [`blender.convert`](adapters.md#blender), [`importers.read_scene`](geometry.md#importers) | E-MISSING |
| `read_motion(path: Path) -> Motion` | BVH, CSV: recorded movement |  | E-READ |
| `read_results_file(path: Path) -> RunId` | VTK, HDF5: results made elsewhere | [`writer.store_foreign`](results.md#writer) | E-READ |
| `report_import(data: ImportData) -> ImportReport` | What was read, changed, and lost |  |  |
| `refresh_file(item: ItemId) -> RefreshReport` | Reads a changed file again and keeps regions, loads, and materials | [`importers.import_file`](geometry.md#importers), [`importers.match_regions`](geometry.md#importers), [`project.mark_out_of_date`](core.md#project) | E-READ |
| `match_regions(old: Part, new: Part) -> RefreshReport` | By place, size, and direction. An unsure match is shown, never accepted | [`selection.select_by_rule`](geometry.md#selection) |  |

**Used by:** [file_api](python.md#file-api), [single_file](geometry.md#single-file), [worker](geometry.md#worker)

(exporters)=
## Exporters: `exporters`

Takes shapes, environments, meshes, and results out in open formats, at any stage.

**Files:** `export/export.cpp`, `export/shape.cpp`, `export/scene.cpp`, `export/mesh.cpp`, `export/results.cpp`  
**For:** {need}`REQ-OPEN-002`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `export_file(item: ItemId, path: Path, options: ExportOptions) -> ExportReport` | Finds the kind from the item and the file ending, and lists what the format cannot hold | [`exporters.export_shape`](geometry.md#exporters), [`exporters.export_scene`](geometry.md#exporters), [`exporters.export_mesh`](geometry.md#exporters), [`exporters.export_results`](geometry.md#exporters), [`privacy.list_private`](core.md#privacy), [`origin.stamp`](results.md#origin) | E-DISK, E-EXPORT |
| `export_shape(part: PartId, path: Path) -> ExportReport` | STEP, IGES, BREP, STL, OBJ, PLY, 3MF, glTF. Exact CAD only if the part came as CAD |  | E-EXPORT |
| `export_scene(scene: SceneId, path: Path) -> ExportReport` | Whole environment, with or without the robot: OpenUSD, glTF, OBJ, FBX, COLLADA, .blend | [`scene.read_display_shapes`](core.md#scene), [`blender.convert`](adapters.md#blender) | E-EXPORT |
| `export_mesh(mesh: MeshId, path: Path) -> ExportReport` | Gmsh, VTK, Abaqus, Nastran, CGNS, MED, SU2, FEBio, OpenFOAM, STL. Regions are kept as named groups | [`gmsh.mesh_io`](adapters.md#gmsh), [`meshio.convert_mesh`](adapters.md#meshio) | E-EXPORT |
| `export_results(run: RunId, path: Path, time: Range) -> ExportReport` | VTK, HDF5, CSV, moving OpenUSD or glTF, pictures, film, WAV | [`reader.read_field`](results.md#reader), [`reader.follow_surface`](results.md#reader), [`reader.write_results_layer`](results.md#reader) | E-EXPORT |
| `export_solver_case(study: StudyId, tool: ToolName, path: Path) -> ExportReport` | The tool's own input files, ready to run without this platform | [`contract.write_input`](adapters.md#contract) | E-EXPORT |

**Used by:** [single_file](geometry.md#single-file), [worker](geometry.md#worker)

(single-file)=
## Work on one file: `single_file`

One step on one file, with no project and no other step needed.

**Files:** `single_file.cpp`  
**For:** {need}`REQ-OPEN-001`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `mesh_file(source: Path, target: Path, options: MeshOptions) -> Quality` | Mesh an STL, STEP, OBJ, or other shape, and save the mesh | [`importers.import_file`](geometry.md#importers), [`repair.find_problems`](geometry.md#repair), [`meshing.make_mesh`](geometry.md#meshing), [`exporters.export_mesh`](geometry.md#exporters) | E-READ, E-UNIT, E-MESH |
| `repair_file(source: Path, target: Path, options: RepairOptions) -> RepairReport` | Repair a scan and save it | [`importers.import_file`](geometry.md#importers), [`repair.repair_shape`](geometry.md#repair), [`exporters.export_shape`](geometry.md#exporters) | E-READ, E-SHAPE |
| `convert_file(source: Path, target: Path) -> ExportReport` | From one format to another | [`importers.import_file`](geometry.md#importers), [`exporters.export_file`](geometry.md#exporters) | E-READ, E-EXPORT |
| `check_file(source: Path) -> list[Problem]` | Quality of any mesh or shape | [`importers.import_file`](geometry.md#importers), [`meshing.check_quality`](geometry.md#meshing), [`repair.find_problems`](geometry.md#repair) | E-READ |

**Used by:** [worker](geometry.md#worker)

(environment)=
## Environment preparation: `environment`

Turns a scene made for pictures into one that can be simulated.

**Files:** `environment/gaps.cpp`, `environment/suggest.cpp`  
**For:** {need}`REQ-IMP-004`, {need}`REQ-ENV-002`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `find_gaps(scene: SceneData) -> list[Gap]` | Open shapes, missing thickness, material, size, light strength | [`repair.find_problems`](geometry.md#repair), [`materials.missing_for`](core.md#materials), [`environment.check_size`](geometry.md#environment), [`environment.find_floor`](geometry.md#environment) |  |
| `suggest_material(object: ItemId) -> list[Suggestion]` | By name and look. The user confirms | [`materials.find_material`](core.md#materials) |  |
| `check_size(scene: SceneData) -> list[Gap]` | Compares doors and chairs with usual sizes |  |  |
| `find_floor(scene: SceneData) -> Surface` | Floor, steps, and gaps, for walking |  |  |
| `set_detail(object: ItemId, level: DetailLevel) -> None` | Fixed, rigid, or flexible, and its part in air and sound | [`project.apply_change`](core.md#project) |  |

**Used by:** [importers](geometry.md#importers), [world](engine.md#world)

(mesh-input)=
## Meshes from elsewhere: `mesh_input`

Uses a mesh made by another program, or makes a new one from it.

**Files:** `import/mesh.cpp`  
**For:** {need}`REQ-OPEN-001`, {need}`REQ-MESH-001`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `read_mesh(path: Path) -> MeshId` | Gmsh, VTK, Abaqus, Nastran, CGNS, MED, SU2, FEBio, OpenFOAM, with their named groups | [`gmsh.mesh_io`](adapters.md#gmsh), [`meshing.check_quality`](geometry.md#meshing), [`meshing.store_mesh`](geometry.md#meshing), [`meshio.convert_mesh`](adapters.md#meshio) | E-READ |
| `surface_of(mesh: MeshId) -> Part` | Outer surface of a volume mesh, so it can be meshed again | [`repair.find_problems`](geometry.md#repair) |  |

**Used by:** [importers](geometry.md#importers)

(parts)=
## Part tools: `parts`

Simple shapes, joints, regions, and spaces for air.

**Files:** `parts/shapes.cpp`, `parts/joints.cpp`, `parts/fluid_space.cpp`  
**For:** {need}`REQ-REP-003`, {need}`REQ-PHY-003`, {need}`REQ-EDIT-003`, {need}`REQ-PHY-005`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `make_shape(kind: box\|ball\|tube\|cone\|text, sizes: dict) -> Part` | Simple shapes |  |  |
| `combine(a: PartId, b: PartId, how: join\|cut\|common) -> Part` | Joins or cuts shapes |  | E-SHAPE |
| `add_joint(a: PartId, b: PartId, kind: JointKind) -> Joint` | Ideal, compliant, or real surfaces |  |  |
| `name_region(faces: FaceSet, name: str) -> RegionId` | Loads attach to names, so they survive a new mesh |  |  |
| `find_attachments(muscle: PartId, bone: PartId) -> list[RegionId]` | Where a muscle meets bone. A person checks it |  |  |
| `make_fluid_space(solid: list[PartId], box: Box) -> Part` | Air around, or space inside | [`parts.combine`](geometry.md#parts) | E-SHAPE |
| `make_axes(item: ItemId, how: points\|long_axis\|joint\|numbers) -> Axes` | Local axes that move with the part | [`project.apply_change`](core.md#project) |  |
| `find_contacts(gap: m, among: Selection) -> list[ContactPair]` | Surfaces close enough to touch. A suggestion, friction is not guessed | [`materials.find_material`](core.md#materials) |  |

**Used by:** [fibres](geometry.md#fibres), [openfoam](adapters.md#openfoam), [repair](geometry.md#repair)

(repair)=
## Shape repair: `repair`

Each repair can be undone and is measured.

**Files:** `repair/find.cpp`, `repair/fix.cpp`, `repair/measure.cpp`  
**For:** {need}`REQ-REP-001`, {need}`REQ-REP-002`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `find_problems(part: PartId) -> list[ShapeProblem]` | Holes, crossings, overlaps, thin gaps |  |  |
| `repair_shape(part: PartId, options: RepairOptions) -> RepairReport` | Closes holes, turns faces, removes crossings and overlaps, on a copy | [`repair.find_problems`](geometry.md#repair), [`repair.measure_change`](geometry.md#repair), [`repair.remove_overlap`](geometry.md#repair) | E-SHAPE |
| `remove_overlap(a: PartId, b: PartId) -> RepairReport` | Between muscles or parts | [`parts.combine`](geometry.md#parts) |  |
| `measure_change(before: Surface, after: Surface) -> Change` | Largest movement and change of volume |  |  |

**Used by:** [environment](geometry.md#environment), [mesh_input](geometry.md#mesh-input), [single_file](geometry.md#single-file), [starter](manager.md#starter), [worker](geometry.md#worker)

(meshing)=
## Meshing: `meshing`

Several linked meshes from one shape.

**Files:** `mesh/make.cpp`, `mesh/layers.cpp`, `mesh/quality.cpp`, `mesh/map.cpp`  
**For:** {need}`REQ-MESH-001`, {need}`REQ-MESH-002`, {need}`REQ-MESH-003`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `make_mesh(part: PartId, physics: Physics, options: MeshOptions) -> MeshId` | Chooses the mesher, runs it, checks, stores | [`ftetwild.mesh`](adapters.md#ftetwild), [`netgen.mesh`](adapters.md#netgen), [`gmsh.mesh`](adapters.md#gmsh), [`meshing.make_layers`](geometry.md#meshing), [`meshing.check_quality`](geometry.md#meshing), [`meshing.store_mesh`](geometry.md#meshing), [`worker.report_progress`](geometry.md#worker), [`meshing.make_path`](geometry.md#meshing), [`meshing.make_grid`](geometry.md#meshing) | E-MESH |
| `make_layers(region: RegionId, layers: Layers) -> Mesh` | Thin layers for skin and for air at walls |  |  |
| `make_path(muscle: PartId) -> Polyline` | Line muscle, tendon, or cable for the whole body |  |  |
| `make_grid(space: PartId, cell: m) -> Grid` | Regular grid for sound |  |  |
| `check_quality(mesh: Mesh, physics: Physics) -> Quality` | Refuses inverted elements, and warns of poor ones |  | E-MESH |
| `store_mesh(mesh: Mesh) -> MeshId` | Keeps it in the cache, by fingerprint of shape and options | [`files.fingerprint`](core.md#files), [`writer.write_mesh`](results.md#writer) |  |
| `map_field(field: Field, target: MeshId) -> Field` | Moves values between two meshes, keeping the total |  |  |

**Used by:** [coupling](engine.md#coupling), [mesh_input](geometry.md#mesh-input), [pffdtd](adapters.md#pffdtd), [selection](geometry.md#selection), [single_file](geometry.md#single-file), [study](engine.md#study), [worker](geometry.md#worker), [world](engine.md#world)

(fibres)=
## Muscle fibres: `fibres`

Fibre directions from one attachment to the other.

**Files:** `mesh/fibres.cpp`  
**For:** {need}`REQ-MESH-001`, {need}`REQ-PHY-003`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `make_fibres(muscle: MeshId, start: RegionId, end: RegionId) -> FibreField` | Follows a flow-like field between the ends | [`fenicsx.solve`](adapters.md#fenicsx), [`parts.find_attachments`](geometry.md#parts), [`fibres.measure_fibres`](geometry.md#fibres) |  |
| `measure_fibres(fibres: FibreField) -> FibreFacts` | Length and angle, to compare with published values |  |  |

(selection)=
## Selection: `selection`

Finds the right faces among thousands.

**Files:** `selection/pick.cpp`, `selection/rules.cpp`  
**For:** {need}`REQ-EDIT-002`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `pick_in_area(area: ScreenArea, kind: PickKind) -> Selection` | Items inside a box or lasso |  |  |
| `select_by_rule(rules: list[SelectRule], within: ItemId) -> Selection` | Size, direction, material, name, number, or quality | [`meshing.check_quality`](geometry.md#meshing) |  |
| `select_by_result(run: RunId, name: FieldName, limit: Range) -> Selection` | Elements above or below a value | [`reader.find_values`](results.md#reader) |  |
| `grow(selection: Selection, how: neighbours\|smooth\|invert\|shrink) -> Selection` | Changes a selection step by step |  |  |

**Used by:** [importers](geometry.md#importers), [project_api](python.md#project-api), [view_tools](desktop.md#view-tools)
