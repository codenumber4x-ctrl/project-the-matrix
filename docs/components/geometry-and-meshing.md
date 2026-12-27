# Geometry and meshing

![Mesh page of the mockup](../../design/gui/screens/mesh-normal-dark.webp)

*Mesh page in the mockup, with sample data.*

## Import

| Source | Read with | Notes |
|---|---|---|
| STEP CAD | Open CASCADE | Exact surfaces and assembly structure |
| STL, OBJ, PLY scans | Our importer | No units, so the user chooses |
| URDF robot description | Our importer | Links and joints, usually no real shape inside |
| OpenUSD scenes | OpenUSD | Robots and environments |
| Blender files | Blender, run separately | Used for Z-Anatomy |

## Repair

In this order: close holes, make faces point outward, remove self-intersections, remove
overlaps between parts, close small gaps that should touch. After each, measure how far the
surface moved and how much the volume changed.

## Meshes

One geometry gives several meshes, linked through named regions.

| Used for | Mesh | Made with |
|---|---|---|
| Bone, muscle, tendon | Tetrahedra, with elements suited to nearly incompressible tissue | fTetWild, Netgen |
| Skin and thin parts | Shells or thin layers | Our layer tool |
| Cables and tendons, simplified | Beams | Our path tool |
| Air | Mostly boxes, with thin layers at walls | OpenFOAM's snappyHexMesh |
| Sound waves | Regular grid | PFFDTD's own tool |
| Images | Triangles | The original surface |

Ordinary linear tetrahedra become falsely stiff in nearly incompressible tissue. The
platform warns when a tissue material is used with them.

**Quality measures shown:** inverted elements, element shape, smallest angle, size change
between neighbours, distance from the original surface, and layer thickness at walls.

## From Z-Anatomy to a simulation body

```mermaid
flowchart TD
  A[Export parts from Blender] --> B[Match names to bones, muscles, skin]
  B --> C[Repair surfaces]
  C --> D[Remove overlaps between muscles]
  D --> E[Mark where muscle meets bone]
  E --> F[Separate tendon from muscle]
  F --> G[Volume mesh]
  G --> H[Compute fibre directions]
  H --> I[Assign materials]
  I --> J{Quality and volume check}
  J -- fail --> C
  J -- pass --> K[Simulation body]
```

- **Attachments** need a person to check them.
- **Fibre directions** come from a flow-like field running from one attachment to the
  other. Z-Twin, a 2026 preprint, used this method on Z-Anatomy leg muscles.
- **Skin thickness** is not in the atlas and must come from published values.
- The result is an adapted model, so it is shared under CC BY-SA 4.0, apart from our code.

These steps are general. A robot with cables or artificial muscles uses the same tools.

## Designs

```{spec} Import keeps originals and structure
:id: DES-GEO-001
:status: proposed
:links: REQ-IMP-001, REQ-IMP-002, REQ-IMP-003

Copy the source file into the project unchanged. Build our own part tree from it and list
anything that could not be read.
```

```{spec} Repair with measured change
:id: DES-GEO-002
:status: proposed
:links: REQ-REP-001, REQ-REP-002

Each repair is an undoable command that reports the largest surface movement and the
volume change. Above a limit set by the user, it asks first.
```

```{spec} Named regions and fluid spaces
:id: DES-GEO-003
:status: proposed
:links: REQ-REP-003

Conditions attach to named regions, not mesh elements, so they survive remeshing. Fluid
spaces are made by closing openings and subtracting the solid.
```

```{spec} Body preparation workflow
:id: DES-GEO-004
:status: proposed
:links: REQ-IMP-001, REQ-REP-001

Attachments, tendon separation, and fibre directions are general tools, tested first on
the Z-Anatomy arm.
```

```{spec} Several linked meshes
:id: DES-MESH-001
:status: proposed
:links: REQ-MESH-001

Meshes made from one geometry share region names, so results can pass between them.
```

```{spec} Quality gate
:id: DES-MESH-002
:status: proposed
:links: REQ-MESH-002

Every element must have a positive Jacobian. Other measures have warning limits for each
kind of physics, and the worst elements are shown in the 3D view.
```

```{spec} Mesh refinement study
:id: DES-MESH-003
:status: proposed
:links: REQ-MESH-003

Repeat a study on at least three mesh sizes, and plot a chosen result with its estimated
error.
```
