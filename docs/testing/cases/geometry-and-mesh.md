# Geometry and mesh tests

Shapes must stay true, and bad meshes must be stopped.

```{needtable}
:filter: docname == "testing/cases/geometry-and-mesh"
:columns: id as "Test";title as "Name";tags as "Kind"
:style: table
:sort: id
```

```{test} STEP there and back
:id: TST-GEO-101
:status: approved
:tags: verification, D1
:links: TST-GEO-001, REQ-IMP-002

**Do:** Write and read a part with seven named faces.

**Compare with:** Exact volume and area.

**Pass:** Error below 1e-9. All seven names kept.
```

```{test} Closed surface with units asked
:id: TST-GEO-102
:status: approved
:tags: integration, D1
:links: TST-GEO-001, REQ-IMP-001

**Do:** Import an STL file, which holds no unit.

**Compare with:** The known size.

**Pass:** The unit is asked for. The size is correct.
```

```{test} Original stays the same
:id: TST-GEO-103
:status: approved
:tags: integration, D1
:links: TST-GEO-001, REQ-IMP-003

**Do:** Take fingerprints of the file before and after a full study.

**Compare with:** Each other.

**Pass:** Identical.
```

```{test} Four kinds of robot
:id: TST-GEO-104
:status: planned
:tags: integration, D2
:links: TST-GEO-001, REQ-IMP-001

**Do:** Import a wheeled, a legged, an arm, and a muscle-driven robot.

**Compare with:** Part and joint lists counted by hand.

**Pass:** All parts and joints found, or reported as lost.
```

```{test} Planted faults are found
:id: TST-GEO-105
:status: planned
:tags: verification, D2
:links: TST-GEO-001, REQ-REP-001

**Do:** Check a model with 1 hole, 1 crossing, 1 overlap, 1 gap, and 1 reversed patch.

**Compare with:** The planted list.

**Pass:** All five found at the right place. None in the clean model.
```

```{test} Repair change is measured
:id: TST-GEO-106
:status: planned
:tags: verification, D2
:links: TST-GEO-001, REQ-REP-002

**Do:** Repair the faulty model, and compare it with the clean one.

**Compare with:** Distance measured by a separate program.

**Pass:** Reported and measured distance agree within 5 %.
```

```{test} Join, cut, and common part
:id: TST-GEO-107
:status: planned
:tags: verification, D2
:links: TST-GEO-001, REQ-REP-002

**Do:** Combine a cube and a cylinder.

**Compare with:** Exact volumes.

**Pass:** Error below 1e-9.
```

```{test} Fluid space of a pipe
:id: TST-GEO-108
:status: planned
:tags: verification, D5
:links: TST-GEO-001, REQ-REP-003

**Do:** Extract the space inside a bent pipe.

**Compare with:** Exact volume.

**Pass:** Error below 0.5 %.
```

```{test} Touching parts share faces
:id: TST-GEO-109
:status: approved
:tags: integration, D1
:links: TST-GEO-001, TST-MESH-001, REQ-MESH-001

**Do:** Mesh a muscle joined to two tendons after a trip through STEP.

**Compare with:** Shared faces counted on both sides.

**Pass:** Equal counts, no double points.
```

```{test} Z-Anatomy arm
:id: TST-GEO-110
:status: planned
:tags: integration, D2
:links: TST-GEO-002, REQ-REP-001

**Do:** Prepare bones, muscles, and skin of one arm.

**Compare with:** Volumes of the original shapes.

**Pass:** Closed, no overlap, volume change below 2 % per part.
```

```{test} Fibre directions
:id: TST-GEO-111
:status: approved
:tags: verification, D1
:links: TST-GEO-002, REQ-MESH-001

**Do:** Calculate fibres in a straight and in a spindle-shaped muscle.

**Compare with:** Exact direction in the straight one.

**Pass:** Below 1 degree. Every element has one direction.
```

```{test} Inside-out element stops the run
:id: TST-MESH-101
:status: approved
:tags: unit, D1
:links: TST-MESH-001, REQ-MESH-002

**Do:** Turn one element inside out.

**Compare with:** The element's number.

**Pass:** The run is refused, and that element is named and shown.
```

```{test} Element point order
:id: TST-MESH-102
:status: approved
:tags: unit, D1
:links: TST-MESH-001, REQ-MESH-002

**Do:** Send a mesh from each mesher to each solver and to ParaView.

**Compare with:** Exact volume.

**Pass:** Positive volume in all.
```

```{test} Expected error reduction
:id: TST-MESH-103
:status: approved
:tags: verification, D1
:links: TST-MESH-001, REQ-MESH-003

**Do:** Solve a known problem on three meshes, with linear and curved elements.

**Compare with:** Order 2 and order 3.

**Pass:** Within 0.1 of the order.
```

```{test} One part, three meshes
:id: TST-MESH-104
:status: planned
:tags: integration, D5
:links: TST-MESH-001, REQ-MESH-001

**Do:** Mesh one arm for tissue, air, and sound.

**Compare with:** The arm's surface.

**Pass:** Each passes its own quality limits.
```

```{test} Same input, same mesh
:id: TST-MESH-105
:status: approved
:tags: integration, D1
:links: TST-MESH-001, REQ-OUT-001

**Do:** Create a mesh twice.

**Compare with:** The first mesh.

**Pass:** Identical, or the stored mesh is used and this is recorded.
```

```{test} One room from three formats
:id: TST-IMP-101
:status: planned
:tags: integration, D5
:links: TST-IMP-001, REQ-IMP-004

**Do:** Load the same furnished room as OpenUSD, glTF, and FBX.

**Compare with:** Sizes, positions, and object count of the first scene.

**Pass:** Positions within 1 mm. Every difference is in the report.
```

```{test} What a picture scene lacks
:id: TST-IMP-102
:status: planned
:tags: unit, D5
:links: TST-IMP-001, REQ-IMP-004

**Do:** Load a scene with ten planted gaps: open walls, no materials, wrong size.

**Compare with:** The planted list.

**Pass:** All ten are named, and nothing else is.
```

```{test} Looks are kept
:id: TST-IMP-103
:status: planned
:tags: verification, D5
:links: TST-IMP-001, REQ-VIEW-004

**Do:** Load a room with textures, five lights, and two cameras, then render it.

**Compare with:** The same room rendered directly.

**Pass:** Same objects, lights, and cameras. Difference below the limit set in T13.
```

```{test} Robot with COLLADA shapes
:id: TST-IMP-104
:status: planned
:tags: integration, D2
:links: TST-IMP-001, REQ-IMP-001

**Do:** Import a URDF robot whose shapes are `.dae` files.

**Compare with:** Its known links, joints, and size.

**Pass:** All links have shapes. Error below 1e-6 m.
```

## Start anywhere, and take everything out

```{test} Mesh an STL alone
:id: TST-OPEN-101
:status: planned
:tags: integration, D2
:links: TST-OPEN-001, REQ-OPEN-001

**Do:** Run `matrix mesh ball.stl -o ball.msh` in an empty folder, with no project.

**Compare with:** The ball's known volume and radius.

**Pass:** Volume within 1 %. No inverted elements. No project files are made.
```

```{test} Mesh from every shape format
:id: TST-OPEN-102
:status: planned
:tags: integration, D2
:links: TST-OPEN-001, REQ-OPEN-001

**Do:** Mesh the same part from STEP, IGES, BREP, STL, OBJ, PLY, 3MF, and glTF.

**Compare with:** The part's known volume.

**Pass:** Volume within 1 % for each.
```

```{test} Export and read back
:id: TST-OPEN-103
:status: planned
:tags: verification, D2
:links: TST-OPEN-001, REQ-OPEN-002

**Do:** Export a shape, environment, mesh, and result in every listed format. Read each with another program.

**Compare with:** Sizes, named groups, and values before export.

**Pass:** Same within the format's own precision. Every loss is in the report.
```

```{test} Solver files run without the platform
:id: TST-OPEN-104
:status: planned
:tags: integration, D2
:links: TST-OPEN-001, REQ-OPEN-002

**Do:** Export a study as a FEBio file and an OpenFOAM case. Run both directly.

**Compare with:** The same study run in the platform.

**Pass:** Same result within the solver's tolerance.
```

```{test} Go back after solving
:id: TST-OPEN-105
:status: planned
:tags: integration, D2
:links: TST-OPEN-001, REQ-OPEN-001

**Do:** Solve, change a shape, look at the old result, undo, then change it again and solve.

**Compare with:** The state before each change.

**Pass:** Old results stay readable and are marked. Undo makes them fit again. Only changed steps run again.
```
