# Scenes with OpenUSD

OpenUSD describes the robot, its surroundings, cameras, and lights in one scene that can be
made of many files. It is used for layout and appearance. It does not hold the physics
set-up or large results.

![Environment window of the mockup](../../design/gui/screens/window-environment-dark.webp)

*Environment window in the mockup, with sample data.*

## What goes where

| Information | Stored in | Why |
|---|---|---|
| Parts, positions, hierarchy | OpenUSD | Its main purpose |
| Surface shapes for display | OpenUSD | Fast to show and render |
| Appearance, lights, cameras | OpenUSD | Other tools can read them |
| Exact CAD | Original STEP file | OpenUSD would lose exact surfaces |
| Volume meshes and fibre directions | HDF5 | Large, and used by solvers |
| Material physics | YAML material library | Units and sources needed |
| Studies and conditions | YAML | Easy to read and compare |
| Results | HDF5, linked by name | Too large for the scene |
| Smoke, dust, and other volumes | OpenVDB, linked from OpenUSD | OpenUSD refers to such files, it does not store them |

OpenUSD's physics part covers rigid bodies, joints, and collisions. We found nothing in it
for soft tissue, muscles, sound, or sensors, so those use our own names.

## Files

```text
scene/
  main.usda            joins everything below
  robot/
    robot.usda         part tree, joints, regions
    parts/*.usdc       surfaces, one file per part
    skin.usda          appearance
  environment/
    room.usda
    props/*.usda
  devices.usda         where sensors and actuators sit
  cameras.usda
  lights.usda
  edits.usda           the user's changes, kept apart from imported files
```

`usda` files are text, so changes can be compared in Git. `usdc` files are binary, for large
shapes.

## Example

```text
#usda 1.0
(
    defaultPrim = "World"
    metersPerUnit = 1
    kilogramsPerUnit = 1
    upAxis = "Z"
)

def Xform "World"
{
    def Xform "Arm" (references = @robot/robot.usda@</Arm>)
    {
        over "Biceps"
        {
            string matrix:part = "biceps"
            string matrix:material = "muscle_active"
            string matrix:detail = "full_fem"
            string[] matrix:regions = ["origin", "insertion", "surface"]
        }
    }

    def Xform "Room" (payload = @environment/room.usda@</Room>) {}
}
```

Names starting with `matrix:` are ours. Other programs ignore them and still show the scene.

## Features we use

| OpenUSD feature | Our use |
|---|---|
| Layers | Imported files stay untouched, and edits sit on top |
| References | One finger design used five times |
| Payloads | A large building loads only when needed |
| Variants | Same robot with thin or thick skin, or two hands |
| Time samples | Recorded motion, moving cameras |
| Applied schemas | Our own checked settings for devices and regions, once the names settle |

## Units and directions

How other scene formats are loaded is in [importing](importing.md). New scenes use metres, kilograms, and Z up. An imported scene keeps its own units, which are
converted when joined. A file without stated units makes the user choose. A test imports the
same box in millimetres, metres, and Y-up and must give the same result.

## How results reach the picture

```mermaid
flowchart LR
  A[Results in HDF5] --> B[Choose time and field]
  B --> C[Move the display surface with the body]
  B --> D[Colour by field, if wanted]
  B --> E[Dust and smoke to OpenVDB]
  C --> F[Temporary scene layer]
  D --> F
  E --> F
  F --> G[3D view]
  F --> H[Renderer]
```

The display surface is finer than the simulation mesh. Each of its points remembers its
place in the mesh, so it follows the deformation. The temporary layer is rebuilt when
needed and never changes the project's scene.

## The renderer link

Mitsuba 3's documentation lists its own scene format and no OpenUSD reader. We therefore
write a converter for shapes, materials, lights, cameras, and volumes. It reports anything
it could not convert. Cycles can be tested as an alternative, since it can be driven from
OpenUSD.

## Exchange with other programs

| Program | Expected use | Loses |
|---|---|---|
| Blender | Arrange and dress scenes, return them | Our settings may be dropped, so we rejoin by part name |
| Isaac Sim, Unreal | Share robots and rooms | Soft tissue and devices |
| ParaView | View geometry and results | Depends on its build. Tested in T1 |

## Designs

```{spec} Scene layout and layers
:id: DES-USD-001
:status: proposed
:links: REQ-ENV-001, REQ-IMP-002, REQ-IMP-003

Imported scenes are kept unchanged. All edits go to our own layer.
```

```{spec} Physics linked by name
:id: DES-USD-002
:status: proposed
:links: REQ-ENV-002, REQ-DEV-002

Each part and region has a fixed ID in the scene. Materials, conditions, devices, and
results refer to it. A missing or repeated ID is an error when opening.
```

```{spec} Results layer for display
:id: DES-USD-003
:status: proposed
:links: REQ-VIEW-001, REQ-VIEW-004

A temporary layer moves the display surface with the results, and is used by both the 3D
view and the renderer.
```

Sources: [OpenUSD terms](https://openusd.org/release/glossary.html),
[physics](https://openusd.org/release/api/usd_physics_page_front.html),
[volumes](https://openusd.org/release/api/usd_vol_page_front.html).
