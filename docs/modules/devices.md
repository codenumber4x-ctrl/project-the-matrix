<!-- Written by build_modules.py from source/. Change the source, not this page. -->

# Device runtime

Sensors, nerves, controllers, and muscle commands, at the rate of real electronics.

| | |
|---|---|
| Runs | As its own process, `matrix-devices` |
| Folder | `devices/` |
| Written in | Python |
| Modules | 6 |
| Functions | 28 |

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

**Files:** `sensors/touch.py`, `sensors/camera.py`, `sensors/ear.py`, `sensors/outer_ear.py`, `sensors/middle_ear.py`, `sensors/cochlea.py`, `sensors/hair_cell.py`, `sensors/body.py`  
**For:** {need}`REQ-DEV-002`, {need}`REQ-DEV-003`, {need}`REQ-VIEW-002`, {need}`REQ-VIEW-003`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `place_sensors(region: RegionId, density: Density) -> list[SensorId]` | Even, from a picture, or painted | [`project.apply_change`](core.md#project) |  |
| `sample(sensor: SensorId, time: s) -> Quantity` | Reads the physics where the sensor sits | [`reader.value_at`](results.md#reader) |  |
| `to_signal(value: Quantity, sensor: SensorId) -> Signal` | Response, noise, limits, digitiser | [`circuits.solve_circuit`](devices.md#circuits), [`nerves.touch_spikes`](devices.md#nerves), [`nerves.spindle_rate`](devices.md#nerves), [`nerves.tendon_rate`](devices.md#nerves), [`sensors.ear_signal`](devices.md#sensors) |  |
| `camera_image(light: Image, camera: CameraId) -> Image` | Photons to electrons to numbers, with noise and exposure |  |  |
| `ear_signal(pressure: Signal, ear: SensorId) -> Signal` | Sound in the open to the hearing nerve, one model for each link | [`sensors.to_eardrum`](devices.md#sensors), [`sensors.move`](devices.md#sensors), [`sensors.voltage`](devices.md#sensors), [`nerves.pulse_rate`](devices.md#nerves) |  |
| `to_eardrum(pressure: Signal) -> Signal` | Gain of head, outer ear, and ear canal |  |  |
| `move(eardrum: Signal) -> Signal` | Small bones, fluid, and partition of the cochlea, together |  |  |
| `voltage(movement: Signal) -> Signal` | Of an inner hair cell |  |  |

**Used by:** [runtime](devices.md#runtime), [world](engine.md#world)

(nerves)=
## Nerves: `nerves`

Signals as real nerves carry them.

**Files:** `nerves/touch.py`, `nerves/muscle_senses.py`, `nerves/motor.py`, `nerves/hearing.py`  
**For:** {need}`REQ-DEV-003`, {need}`REQ-DEV-004`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `touch_spikes(stress: Field, fibres: list[Fibre]) -> SpikeTrains` | Skin pressure to spikes | [`touchsim.spikes`](adapters.md#touchsim) |  |
| `spindle_rate(length: Signal, speed: Signal) -> Signal` | Muscle length and speed |  |  |
| `tendon_rate(force: Signal) -> Signal` | Muscle force |  |  |
| `motor_pool(drive: Signal, pool: MotorPool) -> Signal` | Drive to motor neurons to muscle command |  |  |
| `pulse_rate(voltage: Signal) -> Signal` | Synapse and hearing nerve, as a mean rate |  |  |
| `nerve_delay(signal: Signal, length: m, speed: m/s) -> Signal` | When it arrives |  |  |

**Used by:** [runtime](devices.md#runtime), [sensors](devices.md#sensors)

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
