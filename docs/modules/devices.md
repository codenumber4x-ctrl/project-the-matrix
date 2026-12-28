<!-- Written by build_modules.py from source/. Change the source, not this page. -->

# Device runtime

Sensors, nerves, controllers, and muscle commands, at the rate of real electronics.

| | |
|---|---|
| Runs | As its own process, `matrix-devices` |
| Folder | `devices/` |
| Written in | C++20, with the user's rules in Python |
| Modules | 8 |
| Functions | 40 |

(runtime)=
## Runtime: `runtime`

Runs every device at its own rate inside each physics step.

**Files:** `runtime.py`  
**For:** {need}`REQ-DEV-003`, {need}`REQ-DEV-004`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `run_devices(start: s, end: s) -> DeviceStep` | Sensors, circuits, rule, actuators, in order | [`sensors.sample`](devices.md#sensors), [`circuits.solve_circuit`](devices.md#circuits), [`rule.call_rule`](devices.md#rule), [`actuators.activate`](devices.md#actuators), [`runtime.load_device`](devices.md#runtime), [`sensors.to_signal`](devices.md#sensors), [`nerves.nerve_delay`](devices.md#nerves), [`nerves.motor_pool`](devices.md#nerves) |  |
| `load_device(name: str) -> Device` | Built-in, the user's own, or a plugin | [`plugins.load_plugin`](manager.md#plugins), [`actuators.register_actuator`](devices.md#actuators) | E-PLUGIN |
| `save_state() -> bytes` | For saved points, with the random seed |  |  |

**Used by:** [coupling](engine.md#coupling)

(sensors)=
## Sensors: `sensors`

Physics to signal.

**Files:** `sensors/touch.py`, `sensors/camera.py`, `sensors/body.py`  
**For:** {need}`REQ-DEV-002`, {need}`REQ-DEV-003`, {need}`REQ-VIEW-002`, {need}`REQ-VIEW-003`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `place_sensors(region: RegionId, density: Density) -> list[SensorId]` | Even, from a picture, or painted | [`project.apply_change`](core.md#project) |  |
| `sample(sensor: SensorId, time: s) -> Quantity` | Reads the physics where the sensor sits | [`reader.value_at`](results.md#reader) |  |
| `to_signal(value: Quantity, sensor: SensorId) -> Signal` | Response, noise, limits, digitiser | [`circuits.solve_circuit`](devices.md#circuits), [`nerves.touch_spikes`](devices.md#nerves), [`nerves.spindle_rate`](devices.md#nerves), [`nerves.tendon_rate`](devices.md#nerves), [`hearing.ear_signal`](devices.md#hearing), [`hearing.canal_response`](devices.md#hearing) |  |
| `camera_image(light: Image, camera: CameraId) -> Image` | Photons to electrons to numbers, with noise and exposure |  |  |

**Used by:** [runtime](devices.md#runtime), [world](engine.md#world)

(nerves)=
## Nerves: `nerves`

Signals as real nerves carry them.

**Files:** `nerves/touch.py`, `nerves/muscle_senses.py`, `nerves/motor.py`  
**For:** {need}`REQ-DEV-003`, {need}`REQ-DEV-004`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `touch_spikes(stress: Field, fibres: list[Fibre]) -> SpikeTrains` | Skin pressure to spikes | [`touchsim.spikes`](adapters.md#touchsim) |  |
| `spindle_rate(length: Signal, speed: Signal) -> Signal` | Muscle length and speed |  |  |
| `tendon_rate(force: Signal) -> Signal` | Muscle force |  |  |
| `motor_pool(drive: Signal, pool: MotorPool) -> Signal` | Drive to motor neurons to muscle command |  |  |
| `nerve_delay(signal: Signal, length: m, speed: m/s) -> Signal` | When it arrives |  |  |

**Used by:** [runtime](devices.md#runtime), [sensors](devices.md#sensors)

(hearing)=
## Hearing, first chain: `hearing`

One human ear, from sound to nerve signals. Each link is a table, a circuit, or a line, and can be exchanged for a 3D study. The first trial is in Python, and moves to C++ before a study uses it.

**Files:** `sensors/ear.py`, `sensors/outer_ear.py`, `sensors/middle_ear.py`, `sensors/cochlea.py`, `sensors/hair_cell.py`, `nerves/hearing.py`  
**For:** {need}`REQ-HEAR-001`, {need}`REQ-HEAR-002`, {need}`REQ-HEAR-003`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `read_ear(name: str, changes: dict) -> Ear` | All values of all links, with source, species, and range | [`hearing.check_ear`](devices.md#hearing) | E-INPUT |
| `check_ear(ear: Ear) -> list[Problem]` | Units, ranges, and a load that is counted twice |  |  |
| `ear_signal(sound: Signal, ear: Ear) -> EarSignal` | Every link in order. Warns above the valid level | [`hearing.read_ear`](devices.md#hearing), [`hearing.to_eardrum`](devices.md#hearing), [`hearing.move`](devices.md#hearing), [`hearing.voltage`](devices.md#hearing), [`hearing.pulse_rate`](devices.md#hearing), [`hearing.pulses`](devices.md#hearing), [`hearing.brain_waves`](devices.md#hearing), [`hearing_shapes.solve_link`](devices.md#hearing-shapes) | E-INPUT, E-CONVERGE |
| `to_eardrum(sound: Signal, ear: Ear) -> Signal` | Free field to pressure at the eardrum, from a measured table |  |  |
| `solve_tones(ear: Ear, frequencies: list[float]) -> Curve` | Middle ear and cochlea, one frequency at a time, at a fixed gain |  |  |
| `move(pressure: Signal, ear: Ear) -> Fields` | The same two links together, in time. The gain falls with movement |  | E-CONVERGE |
| `voltage(shear: Signal, ear: Ear) -> Signal` | Movement of the bundle to voltage |  |  |
| `pulse_rate(voltage: Signal, ear: Ear) -> Signal` | Voltage to spikes for each second, three kinds of fibre |  |  |
| `pulses(voltage: Signal, ear: Ear, seed: int) -> SpikeTrains` | The same as single spikes, random but repeatable |  |  |
| `brain_waves(rate: Signal, ear: Ear) -> Signal` | Cochlear nucleus and inferior colliculus. Planned, after the first chain |  |  |
| `threshold(ear: Ear, frequencies: list[float]) -> Curve` | Quietest level that the nerve notices | [`hearing.ear_signal`](devices.md#hearing) |  |
| `compare_with_people(ear: Ear) -> list[Comparison]` | Every link against measured ears, and the known failures | [`hearing.solve_tones`](devices.md#hearing), [`hearing.threshold`](devices.md#hearing), [`compare.load_dataset`](analysis.md#compare) |  |
| `canal_response(turn: Signal, ear: Ear) -> Signal` | Balance: turning of the head to movement of the cupula. Planned, a later step |  |  |

**Used by:** [sensors](devices.md#sensors)

(hearing-shapes)=
## Hearing on true shapes: `hearing_shapes`

The same links in 3D, on published scans. Planned, after the first chain.

**Files:** `hearing/shapes.py`, `hearing/solid.py`  
**For:** {need}`REQ-HEAR-002`, {need}`REQ-HEAR-004`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `find_missing(parts: list[PartId]) -> list[Gap]` | Parts that hearing needs and the shapes lack. Nothing is drawn |  |  |
| `fit_ears(moving: PartId, fixed: PartId) -> Change` | Joins shapes of two people. Gives move, scale, largest gap, and overlap |  | E-SHAPE |
| `solve_link(link: str, ear: Ear, frequencies: list[float]) -> Fields` | Outer ear, middle ear, or cochlea, one frequency at a time. Each is a job of its own | [`hearing_shapes.find_missing`](devices.md#hearing-shapes), [`hearing_shapes.fit_ears`](devices.md#hearing-shapes), [`hearing_shapes.split_membrane`](devices.md#hearing-shapes), [`fenicsx.solve_vibration`](adapters.md#fenicsx), [`febio.solve`](adapters.md#febio) | E-SHAPE, E-MEMORY |
| `split_membrane(mesh: MeshId, places: Field) -> list[RegionId]` | Shelf, bridge, and basilar membrane, from a place value on each point |  |  |

**Used by:** [hearing](devices.md#hearing)

(rule)=
## Controller: `rule`

The user's own rule, in its own process.

**Files:** `rule.py`, `rule_host.py`  
**For:** {need}`REQ-DEV-003`, {need}`REQ-WLD-002`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `load_rule(source: Path\|Callable) -> Rule` | Python, C++, table, or private plugin | [`trust.is_trusted`](core.md#trust), [`plugins.load_plugin`](manager.md#plugins) | E-PLUGIN |
| `call_rule(senses: Senses, time: s) -> MuscleCommand` | on_step(senses, time). Limits are checked | [`plugins.call_plugin`](manager.md#plugins) | E-RULE |
| `queue_input(command: MuscleCommand) -> None` | Commands by hand |  |  |

**Used by:** [runtime](devices.md#runtime), [service](engine.md#service), [world](engine.md#world), [world_api](python.md#world-api)

(actuators)=
## Actuators: `actuators`

Command to force. Muscle comes first, and others use the same form.

**Files:** `actuators/muscle.py`, `actuators/base.py`  
**For:** {need}`REQ-DEV-001`, {need}`REQ-DEV-004`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `activate(command: Signal, muscle: MuscleId) -> Signal` | Command to activation | [`sundials.solve_ode`](adapters.md#sundials), [`actuators.tire`](devices.md#actuators) |  |
| `tire(activation: Signal, muscle: MuscleId) -> Signal` | Fatigue lowers the force available | [`sundials.solve_ode`](adapters.md#sundials) |  |
| `line_force(activation: float, length: m, speed: m/s) -> N` | Level H1, along a path |  |  |
| `active_stress(activation: Field, stretch: Field) -> Field` | Level H2, given to the tissue solver |  |  |
| `heat_made(activation: Signal, speed: Signal) -> Signal` | Heat from work |  |  |
| `register_actuator(kind: ActuatorKind) -> None` | For other actuators later |  |  |

**Used by:** [chrono](adapters.md#chrono), [febio](adapters.md#febio), [fenicsx](adapters.md#fenicsx), [runtime](devices.md#runtime)

(circuits)=
## Circuits: `circuits`

Resistors, capacitors, amplifiers, and digitisers.

**Files:** `circuits/netlist.py`, `circuits/solve.py`  
**For:** {need}`REQ-DEV-001`, {need}`REQ-DEV-003`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `build_equations(circuit: Circuit) -> OdeSystem` | From parts and wires, with a unit check | [`units.dimension_of`](core.md#units) | E-CIRCUIT |
| `solve_circuit(circuit: Circuit, input: Signal) -> Signal` | Voltage over time | [`circuits.build_equations`](devices.md#circuits), [`sundials.solve_ode`](adapters.md#sundials) |  |

**Used by:** [runtime](devices.md#runtime), [sensors](devices.md#sensors)
