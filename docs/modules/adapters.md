<!-- Written by build_modules.py from source/. Change the source, not this page. -->

# Adapters

One for each tool. No adapter knows another.

| | |
|---|---|
| Runs | inside the engine, geometry worker, window, and Python |
| Folder | `adapters/` |
| Written in | C++20, with scripts inside a tool in Python |
| Modules | 23 |
| Functions | 82 |

(contract)=
## Adapter contract: `contract`

The same functions for every tool: solver, mesher, renderer, viewer, or analysis tool. Each call goes to the adapter of the chosen tool.

**Files:** `contract/job_tool.hpp`, `contract/solver.hpp`, `contract/mesher.hpp`, `contract/adapter.hpp`, `contract/tools.cpp`, `register.cpp`  
**For:** {need}`REQ-PHY-001`, {need}`REQ-TOOL-001`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `describe(tool: ToolName) -> list[Feature]` | Every function, setting, unit, and limit |  |  |
| `call(tool: ToolName, function: str, values: dict) -> CallResult` | Any one function of the tool | [`origin.record_event`](results.md#origin) | E-TOOL, E-MISSING |
| `get_option(tool: ToolName, name: str) -> Any` | Value, default, and who changed it |  |  |
| `set_option(tool: ToolName, name: str, value: Any) -> None` | Kept in the project, under the tool's own name | [`settings.write_setting`](core.md#settings) |  |
| `check(step: Step) -> list[Problem]` | What this tool cannot do, or still needs |  |  |
| `estimate(step: Step) -> Estimate` | Time and memory from the mesh size or one short step |  |  |
| `write_input(step: Step, folder: Path) -> list[Path]` | The tool's own files, with units changed | [`units.convert`](core.md#units) | E-INPUT |
| `render_input(step: Step) -> str` | The same files as text, to read or edit |  |  |
| `read_raw(file: Path) -> list[Change]` | Finds lines changed by hand, and keeps them |  |  |
| `abilities() -> Abilities` | Physics, models, and conditions it knows, and whether it can go on or makes its own mesh |  |  |
| `does_not_fit(study: StudyId) -> list[Problem]` | What the study asks for and this solver cannot do | [`contract.abilities`](adapters.md#contract) |  |
| `saved_moments(folder: Path) -> Fields` | All finished moments, also of a run that failed or was stopped |  |  |
| `start(step: Step, limits: Limits) -> ProcessId` | Starts the program, or loads the library | [`process.start_process`](engine.md#process) | E-MISSING, E-TOOL |
| `stop(process: ProcessId) -> None` | Ends it | [`process.end_process`](engine.md#process) |  |
| `progress(process: ProcessId) -> stream[Progress]` | Time, convergence, memory | [`process.read_output`](engine.md#process) |  |
| `read_error(log: Path) -> MatrixError` | The tool's message in our form |  |  |
| `read_results(folder: Path) -> Fields` | Our form and units | [`writer.write_step`](results.md#writer) | E-RESULT |
| `advance(dt: s) -> StepResult` | One step, for coupling |  | E-CONVERGE |
| `get_values(field: FieldName, region: RegionId) -> Field` | Values at a shared surface |  |  |
| `set_values(field: FieldName, region: RegionId, values: Field) -> None` | Values from another solver |  |  |
| `save() -> bytes` | State at this moment |  |  |
| `restore(state: bytes) -> None` | Back to a saved moment |  | E-CHECKPOINT |
| `open_window(tool: ToolName, file: Path) -> None` | The tool's own window, on a copy. Changes are listed afterwards | [`process.start_process`](engine.md#process) |  |

**Used by:** [catalogue](adapters.md#catalogue), [coupling](engine.md#coupling), [exporters](geometry.md#exporters), [failures](engine.md#failures), [forms](desktop.md#forms), [jobs](engine.md#jobs), [preflight](engine.md#preflight), [study](engine.md#study), [tool_window](desktop.md#tool-window), [tools_api](python.md#tools-api), [world](engine.md#world)

(catalogue)=
## Capability catalogue: `catalogue`

What every installed tool can do. Forms, commands, checks, and reference pages come from it.

**Files:** `catalogue/catalogue.py`, `catalogue/labels.yaml`  
**For:** {need}`REQ-PHY-002`, {need}`REQ-TOOL-001`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `build(tool: ToolName) -> Catalogue` | Asks the tool when it is installed or changes | [`contract.describe`](adapters.md#contract) |  |
| `find_feature(tool: ToolName, name: str) -> Feature` | One feature, with its settings |  | E-NOTFOUND |
| `list_features(tool: ToolName, words: str) -> list[Feature]` | Search in one tool or in all |  |  |
| `compare_with_tool(tool: ToolName) -> list[str]` | Names missing on either side | [`contract.describe`](adapters.md#contract) |  |
| `set_label(feature: Feature, label: Available\|Tested\|Validated, proof: TestId) -> None` | Only with a passed test |  |  |

**Used by:** [febio](adapters.md#febio), [forms](desktop.md#forms), [layout](desktop.md#layout), [registry](manager.md#registry), [tool_window](desktop.md#tool-window), [tools_api](python.md#tools-api)

(febio)=
## FEBio adapter: `febio`

Muscle, tendon, skin, contact, and fluid inside tissue. Written in C++, decision 0023. Results come from the text logs first, and from .xplt later.

**Files:** `febio/write_feb.cpp`, `febio/run.cpp`, `febio/study.cpp`, `febio/room.cpp`, `febio/raw.cpp`, `febio/test_material.cpp`  
**Uses these parts of the tool:** .feb input, XML; febio4 -i lift.feb; .xplt results, .log messages; FECoreKernel, to list features  
**For:** {need}`REQ-PHY-001`, {need}`REQ-PHY-003`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `write_feb(step: Step) -> Path` | Mesh, materials, fibres, contact, loads, steps | [`materials.find_material`](core.md#materials), [`febio.add_muscle`](adapters.md#febio) |  |
| `solve(step: Step, folder: Path) -> Fields` | Checks the room, writes, runs, and reads the end of the run | [`febio.check_room`](adapters.md#febio), [`febio.write_feb`](adapters.md#febio), [`process.start_process`](engine.md#process) | E-CONVERGE, E-TOOL, E-RESULT, E-DISK |
| `solve_over_time(step: Step, folder: Path) -> list[Fields]` | The same, with every step | [`febio.solve`](adapters.md#febio) |  |
| `check_room(study: StudyId, folder: Path) -> list[Problem]` | Memory and disk that the mesh needs, before anything is written |  | E-MEMORY, E-DISK |
| `check_raw(raw: dict) -> list[Problem]` | Parts of a study in FEBio's own words, against its list of features | [`catalogue.find_feature`](adapters.md#catalogue) | E-INPUT, E-NOTFOUND |
| `test_material(material: Material, stretches: Range) -> Curve` | One element is pulled, pressed, and sheared. Names ranges where the force falls | [`febio.solve_over_time`](adapters.md#febio) |  |
| `add_muscle(muscle: MuscleId) -> XmlNode` | Active stress along the fibres, with force and speed curves | [`actuators.active_stress`](devices.md#actuators) |  |
| `read_xplt(path: Path) -> Fields` | Movement, stress, contact pressure, fluid pressure |  | E-RESULT |
| `step_library(dt: s) -> StepResult` | Keeps FEBio in memory, for coupling |  | E-CONVERGE |

**Carries out these calls of the [contract](adapters.md#contract):** `write_input` with `write_feb`, `read_results` with `read_xplt`, `advance` with `step_library`

**Used by:** [contract](adapters.md#contract), [preflight](engine.md#preflight), [study](engine.md#study)

(chrono)=
## Project Chrono adapter: `chrono`

Bones, joints, line muscles, whole-body movement.

**Files:** `chrono/build_system.py`, `chrono/muscle_path.py`  
**Uses these parts of the tool:** ChSystemSMC, ChSystemNSC; ChBody, ChLink, ChMesh; DoStepDynamics(dt)  
**For:** {need}`REQ-PHY-001`, {need}`REQ-PHY-003`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `build_system(step: Step) -> ChronoSystem` | Bodies, joints, flexible parts, contact sizes | [`chrono.add_line_muscle`](adapters.md#chrono) | E-INPUT |
| `add_line_muscle(muscle: MuscleId) -> None` | Our level H1 muscle along its path | [`actuators.line_force`](devices.md#actuators) |  |
| `step_system(dt: s) -> StepResult` | Moves on, returns positions and joint forces |  | E-CONVERGE |

**Carries out these calls of the [contract](adapters.md#contract):** `write_input` with `build_system`, `advance` with `step_system`

**Used by:** [contract](adapters.md#contract)

(kratos)=
## Kratos adapter: `kratos`

Structures, and flow with structures.

**Files:** `kratos/write_case.py`, `kratos/run.py`  
**Uses these parts of the tool:** ProjectParameters.json, .mdpa mesh; AnalysisStage.Run()  
**For:** {need}`REQ-PHY-001`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `write_case(step: Step) -> Path` | Parameters, materials, and mesh |  |  |
| `run_stage(folder: Path) -> Fields` | Runs and reads the results |  | E-CONVERGE |

**Carries out these calls of the [contract](adapters.md#contract):** `write_input` with `write_case`, `start` with `run_stage`

**Used by:** [contract](adapters.md#contract)

(moose)=
## MOOSE adapter: `moose`

Contact and structures on many computers. A candidate until trial T5.

**Files:** `moose/write_input.py`, `moose/read_exodus.py`  
**Uses these parts of the tool:** input.i, block format; app-opt -i input.i; Exodus results  
**For:** {need}`REQ-PHY-001`, {need}`REQ-RUN-003`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `write_input_i(step: Step) -> Path` | Mesh, variables, contact with named blocks |  |  |
| `read_exodus(path: Path) -> Fields` | Through VTK |  | E-RESULT |

**Carries out these calls of the [contract](adapters.md#contract):** `write_input` with `write_input_i`, `read_results` with `read_exodus`

**Used by:** [contract](adapters.md#contract)

(openfoam)=
## OpenFOAM adapter: `openfoam`

Air, heat in air, wind, and dust.

**Files:** `openfoam/solver.cpp`, `openfoam/flow_case.cpp`, `openfoam/write_case.cpp`, `openfoam/run.cpp`, `openfoam/read_case.cpp`, `openfoam/dictionary.cpp`, `openfoam/features.cpp`, `openfoam/adapter.cpp`  
**Uses these parts of the tool:** system/controlDict, fvSchemes, fvSolution; blockMesh, snappyHexMesh, decomposePar, reconstructPar; constant/, 0/  
**For:** {need}`REQ-PHY-001`, {need}`REQ-MESH-001`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `write_case_folder(step: Step) -> Path` | Air values, walls, wind, dust, turbulence model | [`materials.find_material`](core.md#materials) |  |
| `solve_case(folder: Path, limits: Limits) -> float` | Cells, then each stage up to the end | [`openfoam.make_cells`](adapters.md#openfoam), [`openfoam.run_task`](adapters.md#openfoam), [`openfoam.run_shared`](adapters.md#openfoam) | E-TOOL |
| `make_cells(folder: Path) -> float` | A plain box with blockMesh. Around a part with snappyHexMesh, not tested yet | [`openfoam.run_task`](adapters.md#openfoam) | E-MESH |
| `run_task(folder: Path, program: str) -> float` | One program of OpenFOAM, without code from the case | [`process.start_process`](engine.md#process) | E-TOOL |
| `run_shared(folder: Path, cores: int) -> float` | Splits, solves, joins. Not tested yet | [`openfoam.run_task`](adapters.md#openfoam) | E-CONVERGE |
| `read_flow(folder: Path) -> Fields` | Finished moments, and tables of flow and residuals |  | E-RESULT |
| `ask_features(tool: Path) -> list[Feature]` | OpenFOAM lists its own conditions, models, schemes, and solvers | [`openfoam.run_task`](adapters.md#openfoam) | E-TOOL |
| `wall_heat(folder: Path) -> Field` | Heat and force at the skin, for the other solvers |  |  |

**Carries out these calls of the [contract](adapters.md#contract):** `write_input` with `write_case_folder`, `start` with `solve_case`, `read_results` with `read_flow`, `describe` with `ask_features`, `get_values` with `wall_heat`

**Used by:** [contract](adapters.md#contract)

(fenicsx)=
## FEniCSx adapter: `fenicsx`

Heat in the body, and the user's own PDEs.

**Files:** `fenicsx/problem.py`, `fenicsx/heat.py`  
**Uses these parts of the tool:** ufl forms, dolfinx.fem; PETSc options  
**For:** {need}`REQ-PHY-001`, {need}`REQ-PHY-004`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `build_problem(equation: Equation, mesh: MeshId) -> PdeProblem` | Unknowns, conditions, materials | [`equations.check_equation`](analysis.md#equations) | E-EQUATION |
| `solve(problem: PdeProblem, dt: s) -> StepResult` | One step or a steady answer |  | E-CONVERGE |
| `heat_step(heat: Field, dt: s) -> Field` | Body temperature from muscle and friction heat | [`actuators.heat_made`](devices.md#actuators), [`fenicsx.build_problem`](adapters.md#fenicsx), [`fenicsx.solve`](adapters.md#fenicsx) |  |

**Carries out these calls of the [contract](adapters.md#contract):** `write_input` with `build_problem`, `advance` with `heat_step`

**Used by:** [contract](adapters.md#contract), [equations](analysis.md#equations), [fibres](geometry.md#fibres)

(mfem)=
## MFEM adapter: `mfem`

Large PDEs, also on graphics cards.

**Files:** `mfem/run.cpp`  
**Uses these parts of the tool:** ParMesh, ParBilinearForm  
**For:** {need}`REQ-PHY-004`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `solve_large(equation: Equation, mesh: MeshId) -> Fields` | Same equations as FEniCSx, larger meshes |  | E-CONVERGE |

**Carries out these calls of the [contract](adapters.md#contract):** `start` with `solve_large`

**Used by:** [contract](adapters.md#contract)

(sundials)=
## SUNDIALS adapter: `sundials`

Circuits, activation, fatigue, and the user's own ODEs.

**Files:** `sundials/ode.cpp`  
**Uses these parts of the tool:** CVODE for ODEs; IDA for equations with side conditions  
**For:** {need}`REQ-PHY-004`, {need}`REQ-DEV-001`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `solve_ode(system: OdeSystem, start: s, end: s, state: Array) -> Signal` | With a chosen error limit, and event times |  | E-CONVERGE |

**Carries out these calls of the [contract](adapters.md#contract):** `advance` with `solve_ode`

**Used by:** [actuators](devices.md#actuators), [circuits](devices.md#circuits), [contract](adapters.md#contract), [equations](analysis.md#equations)

(mitsuba)=
## Mitsuba adapter: `mitsuba`

Realistic pictures, and light reaching the robot's eyes.

**Files:** `mitsuba/convert_scene.py`, `mitsuba/render.py`  
**Uses these parts of the tool:** mi.load_dict(scene); mi.render(scene, spp); Variants for processor, graphics card, colours, or wavelengths  
**For:** {need}`REQ-VIEW-003`, {need}`REQ-VIEW-004`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `convert_scene(scene: SceneId, time: s) -> MitsubaScene` | Shapes, materials, lights, cameras, smoke. Lists what could not be converted | [`scene.read_display_shapes`](core.md#scene), [`scene.surfaces_and_materials`](core.md#scene), [`reader.follow_surface`](results.md#reader) | E-RENDER |
| `render(scene: MitsubaScene, camera: CameraId, rays: int) -> Image` | True light values, with noise kept for eyes |  | E-RENDER, E-GPU, E-LLVM |
| `clean_picture(image: Image) -> Image` | Removes noise, for people only. Never for a robot eye |  |  |
| `render_film(run: RunId, camera: CameraId, times: Range) -> list[Path]` | One picture for each moment, in parallel on a cluster | [`mitsuba.clean_picture`](adapters.md#mitsuba), [`mitsuba.convert_scene`](adapters.md#mitsuba), [`mitsuba.render`](adapters.md#mitsuba) |  |

**Carries out these calls of the [contract](adapters.md#contract):** `write_input` with `convert_scene`, `start` with `render`

**Used by:** [contract](adapters.md#contract), [world](engine.md#world)

(optiland)=
## Optiland adapter: `optiland`

Lenses for cameras and eyes.

**Files:** `optiland/lens.py`  
**Uses these parts of the tool:** Optic, surfaces, wavelengths, fields  
**For:** {need}`REQ-VIEW-003`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `lens_data(lens: Lens) -> LensData` | Focus, blur, distortion, and loss, for the renderer |  |  |
| `improve_lens(lens: Lens, goals: list[Goal]) -> Lens` | Changes shapes and distances toward the goals |  |  |

**Carries out these calls of the [contract](adapters.md#contract):** `start` with `lens_data`

**Used by:** [contract](adapters.md#contract), [world](engine.md#world)

(pffdtd)=
## PFFDTD adapter: `pffdtd`

Low sounds, as waves on a grid.

**Files:** `pffdtd/setup.py`, `pffdtd/run.py`  
**Uses these parts of the tool:** Room file, JSON; Setup and results, HDF5; Processor or graphics card program  
**For:** {need}`REQ-ENV-003`, {need}`REQ-VIEW-002`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `write_room(scene: SceneId, limit: Hz) -> Path` | Surfaces, sources, ears, absorption | [`scene.surfaces_and_materials`](core.md#scene), [`meshing.make_grid`](geometry.md#meshing) |  |
| `solve(room: Path) -> Signal` | Pressure at each ear | [`process.start_process`](engine.md#process), [`pffdtd.write_room`](adapters.md#pffdtd) | E-MEMORY, E-GPU |

**Carries out these calls of the [contract](adapters.md#contract):** `write_input` with `write_room`, `start` with `solve`

**Used by:** [contract](adapters.md#contract), [world](engine.md#world)

(pyroom)=
## Pyroomacoustics adapter: `pyroom`

High sounds, as rays.

**Files:** `pyroom/room.py`, `pyroom/join.py`  
**Uses these parts of the tool:** Room, add_source, add_microphone; compute_rir()  
**For:** {need}`REQ-ENV-003`, {need}`REQ-VIEW-002`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `trace(scene: SceneId, source: Pose, ears: list[Pose]) -> Signal` | Echo pattern of the room | [`scene.surfaces_and_materials`](core.md#scene) |  |
| `join_low_and_high(low: Signal, high: Signal, border: Hz) -> Signal` | One full signal from waves and rays |  |  |
| `hear(room: Signal, sound: Signal, loudness: dB) -> Signal` | What arrives at the ear |  |  |

**Carries out these calls of the [contract](adapters.md#contract):** `start` with `trace`

**Used by:** [contract](adapters.md#contract), [world](engine.md#world)

(touchsim)=
## TouchSim adapter: `touchsim`

Touch nerves of the hand.

**Files:** `touchsim/run.py`  
**Uses these parts of the tool:** Afferent, AfferentPopulation, Stimulus; response()  
**For:** {need}`REQ-DEV-003`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `make_fibres(region: RegionId, density: Density) -> list[Fibre]` | SA1, RA, and PC fibres with their places |  |  |
| `spikes(stress: Field, fibres: list[Fibre]) -> SpikeTrains` | Our skin stress in, spike times out |  |  |

**Carries out these calls of the [contract](adapters.md#contract):** `start` with `spikes`

**Used by:** [contract](adapters.md#contract), [nerves](devices.md#nerves)

(neuron)=
## NEURON adapter: `neuron`

Networks of model neurons. A candidate.

**Files:** `neuron/run.py`  
**Uses these parts of the tool:** h.Section, h.NetCon; h.fadvance()  
**For:** {need}`REQ-DEV-003`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `step_network(input: SpikeTrains, dt: s) -> SpikeTrains` | One step of the user's network |  |  |

**Carries out these calls of the [contract](adapters.md#contract):** `advance` with `step_network`

**Used by:** [contract](adapters.md#contract)

(ftetwild)=
## fTetWild adapter: `ftetwild`

Meshes from imperfect shapes, such as an STL scan.

**Files:** `ftetwild/run.cpp`, `ftetwild/adapter.cpp`  
**Uses these parts of the tool:** FloatTetwild_bin --input a.stl --output a.msh; -e, how far the surface may move  
**For:** {need}`REQ-MESH-001`, {need}`REQ-OPEN-001`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `mesh(surface: Path, options: dict) -> Mesh` | Four-sided elements, then our element order | [`process.start_process`](engine.md#process) | E-MESH, E-MEMORY |

**Carries out these calls of the [contract](adapters.md#contract):** `start` with `mesh`

**Used by:** [contract](adapters.md#contract), [meshing](geometry.md#meshing)

(netgen)=
## Netgen adapter: `netgen`

Meshes from CAD and from clean surfaces.

**Files:** `netgen/run.cpp`  
**Uses these parts of the tool:** OCCGeometry(path); STLGeometry(path); GenerateMesh(maxh, grading)  
**For:** {need}`REQ-MESH-001`, {need}`REQ-OPEN-001`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `mesh(shape: Path, options: dict) -> Mesh` | From STEP or STL. Joins touching parts first |  | E-MESH |

**Carries out these calls of the [contract](adapters.md#contract):** `start` with `mesh`

**Used by:** [contract](adapters.md#contract), [meshing](geometry.md#meshing)

(gmsh)=
## Gmsh adapter: `gmsh`

More ways to mesh, and many mesh file formats. Separate program, in the GPL pack.

**Files:** `gmsh/run.py`  
**Uses these parts of the tool:** gmsh.open, gmsh.merge; gmsh.model.mesh.generate(3); gmsh.model.mesh.optimize; gmsh.write  
**For:** {need}`REQ-MESH-001`, {need}`REQ-OPEN-001`, {need}`REQ-OPEN-002`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `mesh(shape: Path, options: dict) -> Mesh` | From STEP, IGES, BREP, or a closed STL | [`process.start_process`](engine.md#process) | E-MESH, E-MISSING |
| `mesh_io(source: Path, target: Path) -> Path` | Reads and writes other programs' mesh files | [`process.start_process`](engine.md#process) | E-READ, E-EXPORT |

**Carries out these calls of the [contract](adapters.md#contract):** `start` with `mesh`

**Used by:** [contract](adapters.md#contract), [exporters](geometry.md#exporters), [mesh_input](geometry.md#mesh-input), [meshing](geometry.md#meshing)

(meshio)=
## meshio adapter: `meshio`

Mesh file formats without the GPL pack. A candidate.

**Files:** `meshio/convert.py`  
**Uses these parts of the tool:** meshio.read, meshio.write  
**For:** {need}`REQ-OPEN-002`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `convert_mesh(source: Path, target: Path) -> Path` | Keeps named groups where both formats have them |  | E-READ, E-EXPORT |

**Carries out these calls of the [contract](adapters.md#contract):** `start` with `convert_mesh`

**Used by:** [contract](adapters.md#contract), [exporters](geometry.md#exporters), [mesh_input](geometry.md#mesh-input)

(paraview)=
## ParaView adapter: `paraview`

Every filter, plot, and reader of ParaView.

**Files:** `paraview/filters.cpp`, `paraview/state.py`  
**Uses these parts of the tool:** paraview.simple; vtkSMProxyManager; pvserver, for large results  
**For:** {need}`REQ-VIEW-001`, {need}`REQ-TOOL-001`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `load_result(run: RunId) -> SourceId` | Our result file, opened by ParaView's own reader |  |  |
| `call(filter: str, settings: dict) -> FilterId` | By ParaView's own name |  | E-TOOL |
| `save_state(path: Path) -> Path` | Opens later in ParaView itself |  |  |

**Carries out these calls of the [contract](adapters.md#contract):** `call` with `call`, `save` with `save_state`

**Used by:** [contract](adapters.md#contract), [view3d](desktop.md#view3d)

(blender)=
## Blender adapter: `blender`

Reads .blend and Alembic, and opens Blender to arrange a scene.

**Files:** `blender/convert_script.py`, `blender/run.py`  
**Uses these parts of the tool:** blender -b --python script.py; bpy.ops.wm.usd_export, bpy.ops.wm.usd_import  
**For:** {need}`REQ-IMP-004`, {need}`REQ-OPEN-002`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `convert(source: Path, target: Path) -> Path` | Between .blend, Alembic, and OpenUSD, without its window | [`process.start_process`](engine.md#process) | E-MISSING, E-READ |
| `return_scene(path: Path) -> list[Change]` | After the user worked in Blender: what moved, came, or went |  |  |

**Carries out these calls of the [contract](adapters.md#contract):** `start` with `convert`

**Used by:** [contract](adapters.md#contract), [exporters](geometry.md#exporters), [importers](geometry.md#importers)

(pymc)=
## PyMC adapter: `pymc`

Fitting with ranges.

**Files:** `pymc/model.py`  
**Uses these parts of the tool:** pm.Model; pm.sample; ArviZ, to check the answer  
**For:** {need}`REQ-FIT-002`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `sample(parameters: list[Parameter], quick: QuickModel, data: DatasetId) -> FitResult` | Likely values and their range |  | E-FIT |

**Carries out these calls of the [contract](adapters.md#contract):** `start` with `sample`

**Used by:** [contract](adapters.md#contract), [fit](analysis.md#fit)
