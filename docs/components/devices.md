# Sensors, actuators, and controllers

![Devices page of the mockup](../../design/gui/screens/devices-normal-dark.webp)

*Devices page in the mockup, with sample data.*

## Sensors

```text
physical field -> material response -> circuit -> noise and digitiser -> controller
```

| Sensor | Chain |
|---|---|
| Touch skin | Pressure, strain, change of resistance or charge, voltage |
| Ear | Air pressure, moving membrane, voltage |
| Eye | Light, lens, electrons, digital image |
| Temperature | Body temperature, delay, resistance, voltage |
| Muscle length and force | Stretch or load, voltage |

## Actuators

```text
controller -> circuit -> actuator physics -> force, pressure, or active stress
```

| Actuator | Effect on the body |
|---|---|
| Human-like muscle | Active stress along its fibres, or force along a path |
| Tendon | Force along its path |

The first version has human-like muscles and tendons only, following
[decision 0016](../decisions/0016-human-first.md). The chain above does not assume a muscle,
so other actuators can be added later without changing the rest.

## Ways to write a device

Formula, measured table, circuit, ODE, system of ODEs, PDE, or a model imported through
the FMI standard. Stages of different kinds can be joined in one device.

## Motion

- **Recorded:** the robot follows given motion, and the platform computes the force needed.
- **Driven:** actuators produce force, and motion follows.

## Controllers

A controller receives digitised signals and returns commands at its own rate, with its real
delay. The simulation waits for it.

| Kind | How it connects |
|---|---|
| Recorded muscle commands | Table of values over time |
| Python function | Called at each sample |
| C++ function | Called at each sample |

**Missing, late, or damaged signals** can be added on purpose, to test how a controller
copes.

## Designs

```{spec} Devices are chains of replaceable stages
:id: DES-DEV-001
:status: proposed
:links: REQ-DEV-001, REQ-DEV-003

Each stage states its inputs, outputs, and units. Any stage can be replaced or viewed.
```

```{spec} Placement by point or density
:id: DES-DEV-002
:status: proposed
:links: REQ-DEV-002

Place devices singly, in a pattern, or with a density painted on a surface. Each keeps its
place on the body as it deforms.
```

```{spec} Recorded and driven motion
:id: DES-DEV-003
:status: proposed
:links: REQ-DEV-004

Both use the same robot. Recorded motion is applied at joints or on surfaces.
```

```{spec} Controller in simulated time
:id: DES-DEV-004
:status: proposed
:links: REQ-DEV-003

The engine stops at each controller sample, passes signals, waits for commands, and
continues.
```
