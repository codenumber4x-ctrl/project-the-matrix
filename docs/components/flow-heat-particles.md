# Flow, heat, and particles

![OpenFOAM settings window of the mockup](../../design/gui/screens/window-sv_foam-dark.webp)

*OpenFOAM settings window in the mockup, with sample data.*

## Flow

| Where | Simple | Advanced |
|---|---|---|
| Pipes inside the robot | 1D network of pumps, valves, and pipes | 3D flow with moving walls |
| Fluid inside tissue | Not modelled | FEBio's biphasic models |
| Air around the robot | Given wind speed | 3D flow with averaged or resolved turbulence |
| Soft walls and fluid together | Pressure on the wall | Full fluid-structure coupling |

The usual equations for slow air or oil are:

```text
div u = 0
rho (du/dt + u . grad u) = -grad p + div(2 mu D) + rho g
```

## Heat

```text
rho c dT/dt = div(k grad T) + q
```

`q` includes heat from muscles and friction. Heat also crosses contacts, is
carried by fluids, and radiates between surfaces. The result is temperature over the whole
body at all times.

## Particles

Dust is carried by air drag, falls, bounces, or sticks. Results are the number, speed, and
place of impacts, and what stays on the surface. Light dust does not change the air flow.
Heavy dust does, and then both must be solved together.

## Tools

OpenFOAM for air, heat in air, and dust. FEniCSx for heat in solids. SUNDIALS for pipe
networks. FEBio for fluid in tissue. Kratos for strong fluid-structure coupling. FEBio's
source also has a thermal-fluid module, with heat in liquids, gases, and vapour.

## Designs

```{spec} Flow from networks to 3D
:id: DES-FLOW-001
:status: proposed
:links: REQ-PHY-001, REQ-PHY-003

A 1D pipe network can be joined to a 3D section where detail matters. Flow and pressure
must match where they meet.
```

```{spec} Heat over the whole body
:id: DES-FLOW-002
:status: proposed
:links: REQ-PHY-001, REQ-ENV-002

Solve heat in solids and air, joined at the surface. Total heat in and out must balance.
```

```{spec} Particles and deposits
:id: DES-FLOW-003
:status: proposed
:links: REQ-PHY-001

Follow particles through a solved air flow, and store impacts and deposits on the body's
surface.
```
