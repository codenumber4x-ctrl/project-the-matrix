# Sensors, actuators, and controllers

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
| Muscle | Active stress along fibres, or force along a path |
| Electric motor | Equal and opposite turning force on its two parts |
| Hydraulic or pneumatic | Pressure on chamber walls |
| Tendon or cable | Force along its path |
| Custom | Any of these |

Muscle comes first. The others use the same interface.

### Electric motors

| Level | Model | Gives |
|---|---|---|
| 1 | Torque, speed, and efficiency curves | Force and heat |
| 2 | Circuit with magnetic coupling | Current, voltage, torque |
| 3 | Magnetic field solved in 2D or 3D | Losses, ripple, heating by place |

```text
V = R i + L di/dt + Ke w        torque = Kt i - friction
heat = R i^2 + iron losses
```

`V` is voltage, `i` current, and `w` speed. Level 3 needs a magnetic field solver. Elmer is
the first candidate. It includes electromagnetics, and its licence is partly GPL and partly
LGPL, so it would run as a separate program. FEniCSx is the other. The choice is made when a
study needs it.

### Hydraulic drive

Pump, valves, hoses, and chambers form a network of pressures and flows:

```text
(V / K) dP/dt = Q_in - Q_out - dV/dt - leakage
```

`V` is chamber volume, `K` the stiffness of the oil, and `P` its pressure. The network joins
3D flow where detail matters. See [flow](flow-heat-particles.md).

### Battery and power

| Level | Model |
|---|---|
| 1 | Fixed voltage with a current limit |
| 2 | Voltage falling with charge and load, with internal resistance |
| 3 | Electrochemistry and heat, using PyBaMM (BSD-3) |

All drives draw from the same supply, so a strong movement can lower the voltage for the
rest of the robot. Battery and drive heat enter the body's heat study.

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
| Python or C++ function | Called directly at each sample |
| ROS 2 program | Messages, with our simulated clock published on `/clock` |
| Model from another tool | FMI file |
| Recorded commands | Table of values over time |

ROS 2 programs must be set to use simulated time (`use_sim_time`), or their timing will be
wrong. The platform checks this. Because a study is slow, a controller must not contain
real-time waiting limits. Which kinds connect first is the owner's decision.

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

```{spec} Drives and shared power
:id: DES-DEV-005
:status: proposed
:links: REQ-DEV-001, REQ-DEV-003

Motors, hydraulics, and batteries follow the same three levels. All draw from one supply
and give their heat to the body.
```
