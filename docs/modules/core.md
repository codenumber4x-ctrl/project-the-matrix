<!-- Written by build_modules.py from source/. Change the source, not this page. -->

# Core

The project and its rules. Knows nothing about windows or particular solvers.

| | |
|---|---|
| Runs | inside the window, Python, geometry worker, and engine |
| Folder | `core/` |
| Written in | C++20 |
| Modules | 12 |
| Functions | 50 |

(commands)=
## Command layer: `commands`

Every change is a command with a name, inputs, and an undo.

**Files:** `commands/command.hpp`, `commands/command_stack.cpp`, `commands/command_list.cpp`  
**For:** {need}`REQ-START-001`, {need}`REQ-START-003`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `execute(command: Command) -> Result` | Checks, applies, records, and tells listeners | [`validation.check_command`](core.md#validation), [`project.apply_change`](core.md#project), [`history.record`](core.md#history), [`geometry_link.send`](core.md#geometry-link) | E-INPUT, E-LOCKED |
| `undo(steps: int) -> Result` | Goes back | [`project.apply_change`](core.md#project) |  |
| `redo(steps: int) -> Result` | Goes forward again | [`project.apply_change`](core.md#project) |  |
| `list_commands() -> list[CommandInfo]` | Every command, with inputs and help. The CLI and forms are checked against it |  |  |
| `subscribe(listener: Listener) -> Token` | Tells the window what changed |  |  |

**Used by:** [app](desktop.md#app), [forms](desktop.md#forms), [pages](desktop.md#pages), [project_api](python.md#project-api), [tool_window](desktop.md#tool-window)

(history)=
## History: `history`

What was done, when, and from where.

**Files:** `commands/history.cpp`  
**For:** {need}`REQ-START-001`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `record(command: Command, change: ChangeSet) -> None` | Adds one line |  |  |
| `as_python(range: Range) -> str` | Writes past actions as a script |  |  |
| `compare(a: HistoryId, b: HistoryId) -> list[Change]` | Differences between two moments |  |  |

**Used by:** [commands](core.md#commands), [compare](analysis.md#compare), [console](desktop.md#console), [script_cmd](cli.md#script-cmd)

(project)=
## Project model: `project`

Parts, regions, joints, materials, conditions, devices, and studies.

**Files:** `project/project.cpp`, `project/project_io.cpp`, `project/upgrade.cpp`  
**For:** {need}`REQ-START-002`, {need}`REQ-START-003`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `create_project(path: Path, name: str) -> Project` | Makes the folder and its first files | [`files.write_safely`](core.md#files) | E-DISK |
| `open_project(path: Path) -> OpenResult` | Checks version and settings, then loads | [`files.read_settings`](core.md#files), [`project.upgrade`](core.md#project), [`validation.check_ids`](core.md#validation), [`files.lock_project`](core.md#files) | E-FORMAT, E-VERSION |
| `save_project() -> Result` | Saves only what changed | [`files.write_safely`](core.md#files), [`scene.save_edits`](core.md#scene) | E-DISK |
| `upgrade(project: RawProject) -> Project` | Brings an older format up to date, on a copy |  | E-VERSION |
| `apply_change(change: ChangeSet) -> ChangeSet` | Changes the model, and returns the way back | [`project.mark_out_of_date`](core.md#project) |  |
| `find_item(id: ItemId) -> Item` | Finds anything by its fixed ID |  | E-NOTFOUND |
| `list_items(filter: Filter) -> list[Item]` | Tree of parts, with their state |  |  |
| `problems() -> list[Problem]` | Present problems of the project | [`validation.validate_study`](core.md#validation) |  |
| `mark_out_of_date(id: ItemId) -> None` | A changed shape makes its mesh and results out of date. Nothing is deleted, and old results stay readable |  |  |
| `recent_projects() -> list[Path]` | For the start screen | [`settings.read_setting`](core.md#settings) |  |
| `list_autosaves(path: Path) -> list[Autosave]` | For recovery after a crash |  |  |

**Used by:** [app](desktop.md#app), [commands](core.md#commands), [environment](geometry.md#environment), [pages](desktop.md#pages), [project_api](python.md#project-api), [report](analysis.md#report), [sensors](devices.md#sensors), [view3d](desktop.md#view3d), [world](engine.md#world)

(scene)=
## Scene: `scene`

The robot and its surroundings in one OpenUSD scene made of layers.

**Files:** `scene/scene.cpp`, `scene/layers.cpp`, `scene/zones.cpp`  
**For:** {need}`REQ-ENV-001`, {need}`REQ-IMP-004`, {need}`REQ-WLD-003`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `add_layer(file: Path, kind: robot\|environment\|object) -> LayerId` | Joins a file without changing it | [`scene.convert_units`](core.md#scene) |  |
| `convert_units(layer: LayerId) -> Transform` | To metres, kilograms, and Z up |  |  |
| `place(item: ItemId, pose: Pose) -> None` | Moves an object, in the edits layer |  |  |
| `load_payloads(zone: Zone) -> list[ItemId]` | Loads detail near the robot, and frees what is far |  |  |
| `read_display_shapes(time: s) -> list[Surface]` | Shapes for the 3D view and renderer |  |  |
| `surfaces_and_materials() -> list[SurfaceInfo]` | Every surface, with its material link | [`materials.find_material`](core.md#materials) |  |
| `save_edits() -> None` | Keeps the user's changes apart from imported files | [`files.write_safely`](core.md#files) |  |

**Used by:** [exporters](geometry.md#exporters), [importers](geometry.md#importers), [mitsuba](adapters.md#mitsuba), [pffdtd](adapters.md#pffdtd), [project](core.md#project), [pyroom](adapters.md#pyroom), [reader](results.md#reader), [starter](manager.md#starter), [validation](core.md#validation), [view3d](desktop.md#view3d), [world](engine.md#world)

(materials)=
## Materials: `materials`

Values with units, sources, and valid ranges, for every kind of physics.

**Files:** `materials/library.cpp`, `materials/material.cpp`  
**For:** {need}`REQ-ENV-002`, {need}`REQ-PHY-001`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `find_material(name: str) -> Material` | From the project, then the library |  | E-NOTFOUND |
| `save_material(material: Material) -> None` | Adds a new version. Old runs keep the old one | [`files.write_safely`](core.md#files), [`validation.check_material`](core.md#validation) |  |
| `missing_for(material: Material, physics: Physics) -> list[str]` | Values still needed |  |  |

**Used by:** [environment](geometry.md#environment), [febio](adapters.md#febio), [openfoam](adapters.md#openfoam), [scene](core.md#scene), [starter](manager.md#starter), [study](engine.md#study), [validation](core.md#validation)

(units)=
## Units: `units`

SI inside, any unit outside.

**Files:** `units/quantity.hpp`, `units/parse.cpp`  
**For:** {need}`REQ-IMP-001`, {need}`REQ-PHY-004`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `parse_quantity(text: str, expected: Dimension) -> Quantity` | Reads 20 N or 1.5 mm |  | E-UNIT |
| `convert(value: Quantity, unit: Unit) -> float` | Changes units |  | E-UNIT |
| `dimension_of(expression: Expression) -> Dimension` | For the user's own equations |  | E-UNIT |

**Used by:** [circuits](devices.md#circuits), [compare](analysis.md#compare), [contract](adapters.md#contract), [equations](analysis.md#equations), [forms](desktop.md#forms), [validation](core.md#validation)

(validation)=
## Checks on the model: `validation`

Finds missing or impossible values before anything runs.

**Files:** `validation/validate.cpp`, `validation/schema.cpp`  
**For:** {need}`REQ-ENV-002`, {need}`REQ-MESH-002`, {need}`REQ-RUN-005`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `check_command(command: Command) -> list[Problem]` | Types, units, limits | [`units.convert`](core.md#units) |  |
| `check_ids(project: Project) -> list[Problem]` | Missing or repeated IDs |  |  |
| `check_material(material: Material) -> list[Problem]` | Units, sources, and valid range | [`materials.missing_for`](core.md#materials) |  |
| `validate_study(study: StudyId) -> list[Problem]` | Regions, materials, holds, mesh, units | [`materials.missing_for`](core.md#materials), [`scene.surfaces_and_materials`](core.md#scene) |  |
| `make_schema(kind: FileKind) -> JsonSchema` | One source for file checks, forms, and reference |  |  |

**Used by:** [commands](core.md#commands), [files](core.md#files), [materials](core.md#materials), [preflight](engine.md#preflight), [project](core.md#project)

(files)=
## Files and settings: `files`

Reads and writes safely.

**Files:** `files/atomic_write.cpp`, `files/yaml.cpp`, `files/lock.cpp`  
**For:** {need}`REQ-START-003`, {need}`REQ-OUT-001`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `read_settings(path: Path) -> Tree` | Reads YAML, and names the line of a mistake | [`validation.make_schema`](core.md#validation) | E-CONFIG |
| `write_safely(path: Path, data: bytes) -> None` | Writes beside it, checks, then replaces |  | E-DISK |
| `lock_project(path: Path) -> Lock` | Stops two programs changing one project |  | E-LOCKED |
| `fingerprint(path: Path) -> Hash` | SHA-256, to know if a file changed |  |  |

**Used by:** [importers](geometry.md#importers), [materials](core.md#materials), [meshing](geometry.md#meshing), [origin](results.md#origin), [project](core.md#project), [registry](manager.md#registry), [report](analysis.md#report), [scene](core.md#scene), [settings](core.md#settings), [ssh](engine.md#ssh), [study](engine.md#study), [writer](results.md#writer)

(settings)=
## User settings: `settings`

Which value wins: defaults, cluster, user, project, study, command line.

**Files:** `settings/settings.cpp`  
**For:** {need}`REQ-OUT-001`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `read_setting(name: str) -> Any` | The winning value |  |  |
| `write_setting(name: str, value: Any, level: Level) -> None` | Saves at one level | [`files.write_safely`](core.md#files) |  |
| `combined(study: StudyId) -> Tree` | All final values, saved with each run | [`files.read_settings`](core.md#files) |  |

**Used by:** [contract](adapters.md#contract), [layout](desktop.md#layout), [origin](results.md#origin), [project](core.md#project), [trust](core.md#trust)

(trust)=
## Trust and privacy: `trust`

Unknown code never runs unasked.

**Files:** `security/trust.cpp`, `security/privacy.cpp`  
**For:** {need}`REQ-OUT-002`, {need}`REQ-OUT-004`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `is_trusted(project: Path) -> bool` | False for a new project from someone else | [`settings.read_setting`](core.md#settings) |  |
| `trust_project(project: Path) -> None` | Remembers the user's choice | [`settings.write_setting`](core.md#settings) |  |

**Used by:** [app](desktop.md#app), [console](desktop.md#console), [plugins](manager.md#plugins), [rule](devices.md#rule), [script_cmd](cli.md#script-cmd)

(privacy)=
## Private items: `privacy`

Keeps marked items inside.

**Files:** `security/private_items.cpp`  
**For:** {need}`REQ-OUT-002`, {need}`REQ-OUT-004`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `list_private(project: Project) -> list[ItemId]` | Everything marked as private |  |  |
| `remove_private(files: list[Path]) -> list[Path]` | Leaves marked items out, and lists them | [`privacy.list_private`](core.md#privacy) |  |

**Used by:** [exporters](geometry.md#exporters), [problems](desktop.md#problems), [report](analysis.md#report)

(geometry-link)=
## Link to the geometry worker: `geometry_link`

Sends shape work to its own process, and survives its crash.

**Files:** `links/geometry_client.cpp`  
**For:** {need}`REQ-IMP-003`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `send(job: GeometryJob) -> GeometryResult` | Starts the worker if needed, sends one job, returns its result | [`worker.serve_jobs`](geometry.md#worker), [`geometry_link.cancel`](core.md#geometry-link) | E-WORKER |
| `cancel(job: JobId) -> None` | Ends the worker, project unchanged |  |  |

**Used by:** [commands](core.md#commands), [file_api](python.md#file-api)
