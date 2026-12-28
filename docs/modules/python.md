<!-- Written by build_modules.py from source/. Change the source, not this page. -->

# Python interface

import matrix as mx. The same functions in scripts, Jupyter, the console, and on clusters.

| | |
|---|---|
| Runs | inside python, the command line, Jupyter, and jobs |
| Folder | `python/matrix/` |
| Written in | Python 3.13, nanobind |
| Modules | 7 |
| Functions | 41 |

(project-api)=
## Project objects: `project_api`

The project as Python objects with units.

**Files:** `project.py`, `commands.py`  
**For:** {need}`REQ-START-001`, {need}`REQ-EDIT-004`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `open(path: Path) -> Project` | mx.open("arm.matrix") | [`project.open_project`](core.md#project) | E-FORMAT, E-VERSION |
| `new(path: Path, name: str) -> Project` | mx.new("arm") | [`commands.execute`](core.md#commands) | E-INPUT |
| `current() -> Project` | The project of the window, or the one opened last |  |  |
| `do(command: Command) -> Result` | Sends any command by name. project.execute in Python, as the history of the window shows it | [`commands.execute`](core.md#commands) |  |
| `import_file(path: Path, kind: ImportKind) -> ImportReport` | Same importers as the window | [`commands.execute`](core.md#commands) |  |
| `export_file(item: ItemId, path: Path) -> ExportReport` | Any shape, environment, mesh, result, or solver case | [`commands.execute`](core.md#commands) | E-EXPORT |
| `part(name: str) -> Item` | arm["biceps"], and by kind arm.parts, arm.meshes, arm.studies, arm.runs. item.NAME = VALUE changes one value | [`project.find_item`](core.md#project), [`commands.execute`](core.md#commands) |  |
| `undo(steps: int) -> None` | Goes back | [`commands.undo`](core.md#commands) |  |
| `save() -> None` | Only needed when automatic saving is off | [`project.save_project`](core.md#project) |  |
| `parameters() -> dict[str, Parameter]` | project.parameters["hand_load"] = "20 N" | [`parameters.set_parameter`](core.md#parameters) |  |
| `select(rules: list[SelectRule]) -> Selection` | Same rules as the window | [`selection.select_by_rule`](geometry.md#selection) |  |

**Used by:** [console](desktop.md#console), [script_cmd](cli.md#script-cmd), [verbs](cli.md#verbs)

(file-api)=
## Single files: `file_api`

One step on one file, with no project.

**Files:** `files.py`  
**For:** {need}`REQ-OPEN-001`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `mesh(source: Path, target: Path, options: dict) -> Quality` | mx.mesh("scan.stl", "scan.msh", size="2 mm") | [`geometry_link.send`](core.md#geometry-link) | E-READ, E-MESH |
| `repair(source: Path, target: Path) -> RepairReport` | mx.repair("scan.stl", "clean.stl") | [`geometry_link.send`](core.md#geometry-link) | E-READ, E-SHAPE |
| `convert(source: Path, target: Path) -> ExportReport` | mx.convert("room.fbx", "room.usda") | [`geometry_link.send`](core.md#geometry-link) | E-EXPORT |
| `solve(case: Path, tool: ToolName) -> RunId` | Runs a solver's own file, made elsewhere | [`service.start_run`](engine.md#service) | E-MISSING |
| `show(path: Path) -> None` | Opens a result made elsewhere | [`importers.read_results_file`](geometry.md#importers) | E-READ |

**Used by:** [verbs](cli.md#verbs)

(study-api)=
## Study objects: `study_api`

Checks, runs, and follows studies.

**Files:** `study.py`, `project.py`, `results.py`  
**For:** {need}`REQ-RUN-001`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `check(study: StudyId) -> list[Problem]` | Finds problems, starts nothing | [`service.check_study`](engine.md#service) |  |
| `run(study: StudyId, cores: int, on: ClusterId) -> Run` | Starts, and returns at once or waits | [`service.start_run`](engine.md#service) | E-CHECK |
| `watch(run: RunId) -> Iterator[Progress]` | Progress as it happens | [`service.watch_run`](engine.md#service) |  |
| `log(run: RunId) -> str` | All that a run and its solver have said so far |  |  |
| `stop(run: RunId) -> None` | Stops after the present step, and saves | [`service.stop_run`](engine.md#service) |  |
| `resume(run: RunId) -> Run` | Goes on from the last saved point | [`service.resume_run`](engine.md#service) |  |
| `sweep(study: StudyId, ranges: dict) -> list[Run]` | Repeats with other values | [`service.start_run`](engine.md#service) |  |
| `live(run: RunId, probes: list[Probe]) -> Iterator[Signal]` | Values while it runs | [`service.watch_values`](engine.md#service) |  |

**Used by:** [verbs](cli.md#verbs)

(world-api)=
## World objects: `world_api`

The robot in its surroundings, and the user's own rule.

**Files:** `world.py`  
**For:** {need}`REQ-WLD-001`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `step(dt: s) -> WorldMoment` | One step | [`service.world_step`](engine.md#service) |  |
| `run_until(condition: Condition) -> WorldMoment` | Until a time, contact, or sound | [`service.world_step`](engine.md#service) |  |
| `branch(time: s) -> World` | Continues differently from a saved moment | [`service.world_branch`](engine.md#service) |  |
| `set_rule(rule: Callable[[Senses, s], MuscleCommand]) -> None` | The user's own controller | [`rule.load_rule`](devices.md#rule) |  |

**Used by:** [verbs](cli.md#verbs)

(results-api)=
## Result objects: `results_api`

Values as arrays with units, pictures, and tables.

**Files:** `results.py`  
**For:** {need}`REQ-VIEW-001`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `field(run: RunId, name: FieldName, part: PartId) -> Array` | run["biceps"].stress | [`reader.read_field`](results.md#reader) |  |
| `signal(run: RunId, sensor: SensorId) -> Array` | Sensor output over time | [`reader.read_signal`](results.md#reader) |  |
| `render(run: RunId, camera: CameraId, time: s) -> Path` | One picture or a film | [`service.start_run`](engine.md#service) |  |
| `compare(run: RunId, data: DatasetId) -> Comparison` | Error against a measurement | [`compare.compare_run`](analysis.md#compare) |  |
| `find(run: RunId, name: FieldName, limit: Range) -> list[Found]` | run.find("stress", above="0.2 MPa") | [`reader.find_values`](results.md#reader) |  |

**Used by:** [verbs](cli.md#verbs)

(tools-api)=
## Tool objects: `tools_api`

Every function of every tool: mx.tools.gmsh, mx.tools.febio, and so on.

**Files:** `tools.py`  
**For:** {need}`REQ-TOOL-001`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `describe(tool: ToolName) -> list[Feature]` | All functions and settings | [`catalogue.list_features`](adapters.md#catalogue) |  |
| `option(tool: ToolName, name: str, value: Any) -> Any` | Reads or changes one setting | [`contract.get_option`](adapters.md#contract), [`contract.set_option`](adapters.md#contract) |  |
| `call_function(tool: ToolName, function: str, values: dict) -> CallResult` | mx.tools.gmsh.call(...) | [`contract.call`](adapters.md#contract) | E-TOOL, E-MISSING |
| `native(tool: ToolName) -> module` | The tool's own Python module | [`registry.find_environment`](manager.md#registry) |  |
| `run_native(tool: ToolName, args: list[str]) -> int` | The tool's own command line | [`process.start_process`](engine.md#process) |  |

**Used by:** [tool_cmd](cli.md#tool-cmd)

(numpy-bridge)=
## C++ bridge: `numpy_bridge`

Passes C++ objects and large arrays to Python without copying.

**Files:** `_core.cpp`, `arrays.py`  
**For:** {need}`REQ-START-001`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `bind_core(module: nanobind::module_) -> None` | Makes the core's classes visible |  |  |
| `as_array(field: Field) -> ndarray` | Shares memory, read only | [`reader.read_field`](results.md#reader) |  |
| `raise_error(error: MatrixError) -> None` | Turns a returned error into a Python exception |  |  |
