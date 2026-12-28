<!-- Written by build_modules.py from source/. Change the source, not this page. -->

# Results

One form for every solver.

| | |
|---|---|
| Runs | inside the engine, window, and Python |
| Folder | `core/results/` |
| Written in | C++, HDF5 |
| Modules | 4 |
| Functions | 21 |

(writer)=
## Result writer: `writer`

Saves safely while running.

**Files:** `writer.cpp`, `mesh_file.cpp`, `../engine/study/keep.cpp`  
**For:** {need}`REQ-RUN-004`, {need}`REQ-OUT-001`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `create_run(plan: RunPlan) -> RunId` | Makes the run folder | [`origin.record_origin`](results.md#origin) | E-DISK |
| `write_mesh(mesh: Mesh) -> MeshId` | Points, elements, regions, fibres |  |  |
| `write_step(fields: Fields, time: s) -> None` | Adds one moment, readable while running |  | E-DISK |
| `write_moment(moment: WorldMoment) -> None` | World state, senses, commands | [`writer.write_step`](results.md#writer) |  |
| `write_checkpoint(states: list[bytes], time: s) -> CheckpointId` | All parts at one moment | [`files.fingerprint`](core.md#files) | E-DISK |
| `store_foreign(data: Data) -> RunId` | Results made elsewhere, marked as such |  |  |

**Used by:** [contract](adapters.md#contract), [coupling](engine.md#coupling), [importers](geometry.md#importers), [jobs](engine.md#jobs), [meshing](geometry.md#meshing), [world](engine.md#world)

(reader)=
## Result reader: `reader`

Gives values to every other part.

**Files:** `reader.cpp`, `surface_map.cpp`  
**For:** {need}`REQ-VIEW-001`, {need}`REQ-VIEW-002`, {need}`REQ-VIEW-007`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `open_run(run: RunId) -> RunInfo` | Opens it, also while running or damaged at the end |  | E-RESULT |
| `read_field(run: RunId, name: FieldName, part: PartId, time: s) -> Field` | Whole field, with its unit |  |  |
| `read_signal(run: RunId, id: SignalId) -> Signal` | Values over time |  |  |
| `value_at(point: Point, time: s, name: FieldName) -> Quantity` | One value |  |  |
| `follow_surface(run: RunId, time: s) -> list[Surface]` | Moves the fine display surface with the body |  |  |
| `write_results_layer(run: RunId, time: s) -> LayerId` | Temporary layer that moves shapes with the results | [`reader.follow_surface`](results.md#reader), [`scene.add_layer`](core.md#scene) |  |
| `extreme(run: RunId, name: FieldName, how: max\|min\|total) -> Quantity` | With its place and time |  |  |
| `find_values(run: RunId, name: FieldName, limit: Range, largest: int) -> list[Found]` | Points, elements, or moments by their value | [`reader.read_field`](results.md#reader) |  |

**Used by:** [balance](results.md#balance), [compare](analysis.md#compare), [exporters](geometry.md#exporters), [jobs](engine.md#jobs), [mitsuba](adapters.md#mitsuba), [numpy_bridge](python.md#numpy-bridge), [plots](desktop.md#plots), [results_api](python.md#results-api), [selection](geometry.md#selection), [sensors](devices.md#sensors), [view3d](desktop.md#view3d), [world](engine.md#world), [world_page](desktop.md#world-page)

(origin)=
## Origin of results: `origin`

How each number was made.

**Files:** `origin.cpp`  
**For:** {need}`REQ-OUT-001`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `record_origin(study: StudyId) -> Origin` | Settings, fingerprints, tool versions, computer, seeds | [`settings.combined`](core.md#settings), [`files.fingerprint`](core.md#files), [`registry.list_tools`](manager.md#registry) |  |
| `record_event(event: RunEvent) -> None` | Step halved, detail changed, warning |  |  |
| `stamp(path: Path, run: RunId) -> None` | Puts the run's ID into a picture or table |  |  |

**Used by:** [contract](adapters.md#contract), [coupling](engine.md#coupling), [exporters](geometry.md#exporters), [plots](desktop.md#plots), [report](analysis.md#report), [study](engine.md#study), [view3d](desktop.md#view3d), [writer](results.md#writer)

(balance)=
## Result checks: `balance`

Can this result be trusted?

**Files:** `balance.cpp`  
**For:** {need}`REQ-MESH-003`, {need}`REQ-VIEW-001`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `force_balance(run: RunId) -> Balance` | Loads against reactions | [`reader.read_field`](results.md#reader) |  |
| `energy_balance(run: RunId) -> Balance` | Work, stored energy, heat | [`reader.read_field`](results.md#reader) |  |
| `mass_balance(run: RunId) -> Balance` | Air, dust, and fluid | [`reader.read_field`](results.md#reader) |  |
| `estimate_error(runs: list[RunId]) -> Convergence` | From three mesh sizes or more | [`reader.extreme`](results.md#reader) |  |

**Used by:** [report](analysis.md#report), [study](engine.md#study)
