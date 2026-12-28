<!-- Written by build_modules.py from source/. Change the source, not this page. -->

# Engine

Runs studies. Keeps going when the window closes.

| | |
|---|---|
| Runs | As its own process, `matrix-engine` |
| Folder | `engine/` |
| Written in | C++20 |
| Modules | 11 |
| Functions | 56 |

(service)=
## Service: `service`

What the window and Python may ask of the engine, over gRPC on the same computer.

**Files:** `service/service.cpp`, `service/serve.cpp`, `main.cpp`, `proto/engine.proto`  
**For:** {need}`REQ-START-001`, {need}`REQ-RUN-004`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `serve(address: LocalAddress) -> None` | Listens only on this computer |  |  |
| `check_study(study: StudyId) -> list[Problem]` | Checks, starts nothing | [`preflight.check_all`](engine.md#preflight) |  |
| `start_run(study: StudyId, options: RunOptions) -> RunId` | Checks, then starts | [`study.run_study`](engine.md#study) | E-CHECK |
| `watch_run(run: RunId) -> stream[Progress]` | Progress until the end | [`jobs.watch`](engine.md#jobs) |  |
| `stop_run(run: RunId, how: after_step\|now) -> None` | Stops and saves | [`jobs.stop`](engine.md#jobs) |  |
| `resume_run(run: RunId) -> RunId` | Goes on from a saved point | [`jobs.resume`](engine.md#jobs) |  |
| `world_step(run: RunId, dt: s, until: Condition) -> WorldMoment` | Moves the world on | [`world.step_world`](engine.md#world) |  |
| `world_branch(run: RunId, time: s) -> RunId` | New branch from a saved moment | [`world.branch_from`](engine.md#world) |  |
| `send_input(run: RunId, command: MuscleCommand) -> None` | Commands by hand | [`rule.queue_input`](devices.md#rule) |  |
| `watch_values(run: RunId, probes: list[Probe]) -> stream[Signal]` | Live values for the window and Python | [`jobs.live_values`](engine.md#jobs) |  |

**Used by:** [app](desktop.md#app), [file_api](python.md#file-api), [results_api](python.md#results-api), [study_api](python.md#study-api), [world_api](python.md#world-api), [world_page](desktop.md#world-page)

(study)=
## Study manager: `study`

Which physics, in which order.

**Files:** `study/study.cpp`, `study/prepare.cpp`, `study/mesh.cpp`, `study/shape.cpp`, `study/answer.cpp`, `study/summary.cpp`  
**For:** {need}`REQ-RUN-001`, {need}`REQ-PHY-001`, {need}`REQ-RUN-006`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `run_study(study: StudyId, options: RunOptions) -> RunId` | Runs all steps | [`study.make_plan`](engine.md#study), [`preflight.check_all`](engine.md#preflight), [`origin.record_origin`](results.md#origin), [`jobs.start_plan`](engine.md#jobs), [`contract.saved_moments`](adapters.md#contract) | E-CHECK |
| `make_plan(study: StudyId) -> RunPlan` | Steps, order, and which results can be used again | [`coupling.group_coupled`](engine.md#coupling), [`contract.describe`](adapters.md#contract), [`study.find_reusable`](engine.md#study), [`study.list_outputs`](engine.md#study) |  |
| `sweep(study: StudyId, ranges: dict) -> list[RunId]` | One run for each set of values | [`jobs.start_plan`](engine.md#jobs) |  |
| `refine_study(study: StudyId, sizes: list[m]) -> Convergence` | Same study on three or more meshes | [`meshing.make_mesh`](geometry.md#meshing), [`study.run_study`](engine.md#study), [`balance.estimate_error`](results.md#balance) |  |
| `test_material(material: Material, test: pull\|shear\|twitch) -> Curve` | One element, solved in seconds | [`febio.test_material`](adapters.md#febio), [`materials.find_material`](core.md#materials) |  |
| `find_reusable(step: Step) -> RunId` | An earlier result with the same fingerprints | [`files.fingerprint`](core.md#files) |  |
| `list_outputs(study: StudyId) -> list[Output]` | Values each solver can store, with their size. Needed ones are chosen already | [`contract.describe`](adapters.md#contract), [`preflight.estimate`](engine.md#preflight) |  |

**Used by:** [fit](analysis.md#fit), [service](engine.md#service)

(preflight)=
## Preflight: `preflight`

Stops a bad run in seconds, not hours.

**Files:** `study/check.cpp`  
**For:** {need}`REQ-RUN-002`, {need}`REQ-RUN-005`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `check_all(study: StudyId, place: ClusterId) -> list[Problem]` | Everything below, in order | [`validation.validate_study`](core.md#validation), [`preflight.check_tools`](engine.md#preflight), [`contract.does_not_fit`](adapters.md#contract), [`contract.check`](adapters.md#contract), [`febio.check_raw`](adapters.md#febio), [`febio.check_room`](adapters.md#febio), [`preflight.estimate`](engine.md#preflight) |  |
| `check_tools(study: StudyId) -> list[Problem]` | Installed, right version, fits the others | [`registry.list_tools`](manager.md#registry), [`registry.compare_lock`](manager.md#registry) | E-MISSING |
| `estimate(study: StudyId, place: ClusterId) -> Estimate` | Time, memory, disk, graphics memory. Measures one short step where it can | [`contract.estimate`](adapters.md#contract), [`preflight.read_computer`](engine.md#preflight) |  |
| `read_computer(place: ClusterId) -> Computer` | Cores, memory, disk, graphics cards | [`ssh.run_command`](engine.md#ssh) |  |

**Used by:** [service](engine.md#service), [study](engine.md#study)

(jobs)=
## Job manager: `jobs`

Runs work here or on a cluster.

**Files:** `jobs/jobs.cpp`, `jobs/job.cpp`, `jobs/worker_process.cpp`, `jobs/worker.cpp`, `jobs/lines.cpp`, `jobs/solver_messages.cpp`  
**For:** {need}`REQ-RUN-003`, {need}`REQ-RUN-004`, {need}`REQ-RUN-006`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `start_plan(plan: RunPlan, place: ClusterId) -> RunId` | Here, or through Slurm | [`jobs.start_local`](engine.md#jobs), [`slurm.submit`](engine.md#slurm), [`writer.create_run`](results.md#writer) |  |
| `start_local(step: Step) -> JobId` | Starts within core and memory limits | [`contract.write_input`](adapters.md#contract), [`contract.start`](adapters.md#contract), [`coupling.run_coupled`](engine.md#coupling), [`world.step_world`](engine.md#world) | E-TOOL |
| `watch(run: RunId) -> stream[Progress]` | Time, convergence, memory, messages | [`contract.progress`](adapters.md#contract), [`slurm.read_state`](engine.md#slurm), [`failures.explain`](engine.md#failures), [`contract.read_results`](adapters.md#contract), [`notify.send`](engine.md#notify) |  |
| `stop(run: RunId, how: after_step\|now) -> None` | Saves first when it can | [`contract.save`](adapters.md#contract), [`contract.stop`](adapters.md#contract), [`slurm.cancel`](engine.md#slurm) |  |
| `resume(run: RunId) -> RunId` | Goes on from the last saved point | [`contract.restore`](adapters.md#contract), [`jobs.start_plan`](engine.md#jobs) | E-CHECKPOINT |
| `live_values(run: RunId, probes: list[Probe]) -> stream[Signal]` | Chosen values after each step. Stops the run at a limit if asked | [`reader.value_at`](results.md#reader), [`reader.extreme`](results.md#reader), [`jobs.stop`](engine.md#jobs) |  |

**Used by:** [service](engine.md#service), [study](engine.md#study)

(process)=
## Programs: `process`

Starts, limits, and ends other programs safely. Written in C++, decision 0023.

**Files:** `process/process.cpp`, `process/end_signal.cpp`  
**For:** {need}`REQ-RUN-002`, {need}`REQ-RUN-005`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `start_process(command: list[str], environment: ToolEnv, limits: Limits) -> ProcessId` | In the tool's own environment | [`registry.find_environment`](manager.md#registry) | E-MISSING |
| `read_output(process: ProcessId) -> stream[str]` | Messages, with a size limit |  |  |
| `end_process(process: ProcessId, wait: s) -> int` | Asks first, then ends it and all it started |  |  |

**Used by:** [blender](adapters.md#blender), [contract](adapters.md#contract), [febio](adapters.md#febio), [ftetwild](adapters.md#ftetwild), [gmsh](adapters.md#gmsh), [openfoam](adapters.md#openfoam), [pffdtd](adapters.md#pffdtd), [plugins](manager.md#plugins), [registry](manager.md#registry), [tools_api](python.md#tools-api)

(slurm)=
## Cluster jobs: `slurm`

Turns a run plan into Slurm jobs.

**Files:** `slurm.py`, `templates/job.sh`  
**For:** {need}`REQ-RUN-003`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `make_script(plan: RunPlan, cluster: Cluster) -> list[Path]` | Single, array, chain, or mixed jobs |  |  |
| `submit(plan: RunPlan, cluster: ClusterId) -> list[JobId]` | Copies the inputs, then submits | [`slurm.make_script`](engine.md#slurm), [`ssh.copy`](engine.md#ssh), [`ssh.run_command`](engine.md#ssh) | E-SSH, E-SLURM |
| `read_state(jobs: list[JobId]) -> list[JobState]` | Waiting, running, finished, failed, and why | [`ssh.run_command`](engine.md#ssh) |  |
| `cancel(jobs: list[JobId]) -> None` | Ends jobs | [`ssh.run_command`](engine.md#ssh) |  |
| `fetch(run: RunId, what: Filter) -> Path` | Copies back all or chosen results | [`ssh.copy`](engine.md#ssh) | E-DISK |
| `test_cluster(cluster: ClusterId) -> list[Problem]` | Login, disk, image, one tiny job | [`ssh.run_command`](engine.md#ssh), [`slurm.submit`](engine.md#slurm) |  |

**Used by:** [jobs](engine.md#jobs)

(ssh)=
## Connection to a cluster: `ssh`

Uses the user's own SSH set-up. Stores no passwords.

**Files:** `ssh.py`  
**For:** {need}`REQ-RUN-003`, {need}`REQ-OUT-004`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `run_command(cluster: ClusterId, command: list[str]) -> Output` | One command |  | E-SSH |
| `copy(source: Path, target: Path) -> None` | Continues after a break, and compares fingerprints | [`files.fingerprint`](core.md#files) | E-SSH |
| `open_tunnel(cluster: ClusterId, port: int) -> LocalAddress` | For ParaView on the cluster |  | E-SSH |

**Used by:** [preflight](engine.md#preflight), [slurm](engine.md#slurm), [view3d](desktop.md#view3d)

(coupling)=
## Coupling: `coupling`

Joins physics that affect each other.

**Files:** `coupling.py`, `step_control.py`  
**For:** {need}`REQ-RUN-001`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `group_coupled(study: StudyId) -> list[Group]` | Which steps must be solved together |  |  |
| `run_coupled(group: Group, end: s) -> None` | Steps all parts to the end | [`coupling.advance`](engine.md#coupling), [`origin.record_event`](results.md#origin), [`coupling.choose_step`](engine.md#coupling), [`writer.write_checkpoint`](results.md#writer), [`runtime.save_state`](devices.md#runtime) |  |
| `advance(dt: s) -> StepResult` | Sensors, commands, body, heat, air, until they agree | [`runtime.run_devices`](devices.md#runtime), [`contract.advance`](adapters.md#contract), [`coupling.exchange`](engine.md#coupling), [`coupling.check_agreement`](engine.md#coupling), [`writer.write_step`](results.md#writer) | E-COUPLE |
| `exchange(field: FieldName, source: ToolName, target: ToolName) -> None` | Force, movement, temperature, or heat, with units | [`contract.get_values`](adapters.md#contract), [`contract.set_values`](adapters.md#contract), [`meshing.map_field`](geometry.md#meshing) |  |
| `check_agreement(before: Fields, after: Fields) -> bool` | Below the chosen limit? |  |  |
| `choose_step(history: list[StepResult]) -> s` | Halves after a failure, grows after success |  |  |
| `make_precice_config(group: Group) -> Path` | Its config.xml |  |  |

**Used by:** [jobs](engine.md#jobs), [study](engine.md#study), [world](engine.md#world)

(world)=
## World clock: `world`

The robot in its surroundings, one step at a time, with real delays.

**Files:** `world.py`, `zones.py`, `delays.py`  
**For:** {need}`REQ-WLD-001`, {need}`REQ-WLD-002`, {need}`REQ-WLD-003`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `step_world(dt: s) -> WorldMoment` | Zones, body and room, senses, rule, save | [`world.choose_zones`](engine.md#world), [`scene.load_payloads`](core.md#scene), [`coupling.advance`](engine.md#coupling), [`world.make_senses`](engine.md#world), [`world.deliver_signals`](engine.md#world), [`rule.call_rule`](devices.md#rule), [`writer.write_moment`](results.md#writer) | E-RULE, E-COUPLE |
| `run_until(condition: Condition) -> WorldMoment` | Time, contact, sound, or the user's own | [`world.step_world`](engine.md#world) |  |
| `make_senses(moment: s) -> Senses` | Each sense at its own rate | [`mitsuba.render`](adapters.md#mitsuba), [`optiland.lens_data`](adapters.md#optiland), [`sensors.camera_image`](devices.md#sensors), [`pyroom.trace`](adapters.md#pyroom), [`pffdtd.solve`](adapters.md#pffdtd), [`sensors.sample`](devices.md#sensors), [`pyroom.join_low_and_high`](adapters.md#pyroom), [`pyroom.hear`](adapters.md#pyroom) |  |
| `deliver_signals(time: s) -> Senses` | Only what has arrived by now, by its time stamp |  |  |
| `choose_zones(robot: Pose) -> dict[ItemId, Zone]` | Near is detailed, far is simple. Changes before contact, not at it | [`meshing.map_field`](geometry.md#meshing), [`project.find_item`](core.md#project), [`environment.set_detail`](geometry.md#environment) |  |
| `branch_from(time: s) -> RunId` | Goes back to a saved moment | [`contract.restore`](adapters.md#contract), [`reader.open_run`](results.md#reader) | E-CHECKPOINT |

**Used by:** [jobs](engine.md#jobs), [service](engine.md#service)

(failures)=
## Failures: `failures`

Turns a solver's message into place, time, cause, and next step.

**Files:** `failures.py`, `rules.yaml`  
**For:** {need}`REQ-RUN-005`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `explain(log: Path, tool: ToolName) -> MatrixError` | Finds the first real fault | [`contract.read_error`](adapters.md#contract) |  |
| `suggest(error: MatrixError) -> list[Action]` | What to try. Never changes the physics unasked |  |  |

**Used by:** [jobs](engine.md#jobs), [problems](desktop.md#problems)

(notify)=
## Messages about runs: `notify`

Tells the user when a long run ends or fails.

**Files:** `notify.py`  
**For:** {need}`REQ-START-007`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `send(event: RunEvent) -> None` | To the window, the desktop system, or the user's own mail server | [`notify.send_email`](engine.md#notify), [`settings.read_setting`](core.md#settings) |  |
| `send_email(event: RunEvent) -> None` | Run name and state only, never values. Off until set up | [`privacy.list_private`](core.md#privacy), [`network.connect`](manager.md#network) | E-NET |

**Used by:** [jobs](engine.md#jobs)
