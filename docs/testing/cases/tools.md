# Outside tool tests

Every tool passes the eight steps in the [test plan](../test-plan.md). The tests below keep
known troubles from returning. Each trouble was met in the [tool
checks](../../tool-checks/index.md).

```{needtable}
:filter: docname == "testing/cases/tools"
:columns: id as "Test";title as "Name";tags as "Kind"
:style: table
:sort: id
```

```{test} Feature list is complete
:id: TST-ADP-101
:status: approved
:tags: contract, D1
:links: TST-ADP-001, REQ-PHY-002

**Do:** Read all features from FEBio.

**Compare with:** FEBio's own count: 1 429 in version 4.13.

**Pass:** Equal. Later versions report what changed.
```

```{test} Every setting can be reached
:id: TST-ADP-102
:status: approved
:tags: contract, D1
:links: TST-ADP-001, REQ-PHY-002

**Do:** Write each setting to a file, and read it back.

**Compare with:** FEBio's own list.

**Pass:** Equal for all types of setting.
```

```{test} Changes by hand are kept
:id: TST-ADP-103
:status: approved
:tags: integration, D1
:links: TST-ADP-001, REQ-PHY-002

**Do:** Edit a solver file by hand, change a form, and write again.

**Compare with:** The edited lines.

**Pass:** Kept, and marked.
```

```{test} FEBio: effect of speed
:id: TST-ADP-104
:status: approved
:tags: contract, D1
:links: TST-ADP-001, REQ-PHY-001

**Do:** Shorten an active volume muscle at two speeds.

**Compare with:** Force and speed curve.

**Pass:** Force differs as the curve says. FEBio alone ignores this setting.
```

```{test} FEBio: friction needs the right solver
:id: TST-ADP-105
:status: planned
:tags: contract, D3
:links: TST-ADP-001, REQ-RUN-005

**Do:** Choose friction with the built-in solver.

**Compare with:** The rule that it handles symmetric problems only.

**Pass:** Refused, and another solver is offered.
```

```{test} FEBio: threads are set
:id: TST-ADP-106
:status: approved
:tags: contract, D1
:links: TST-ADP-001, REQ-RUN-002

**Do:** Run with a limit of two cores.

**Compare with:** Processor use.

**Pass:** Never more than two.
```

```{test} Chrono: contact size is set
:id: TST-ADP-107
:status: planned
:tags: contract, D2
:links: TST-ADP-001, REQ-RUN-005

**Do:** Leave out the contact radius.

**Compare with:** The rule that it must be set.

**Pass:** Refused. The 20-node brick is not offered.
```

```{test} MOOSE: contact names its block
:id: TST-ADP-108
:status: planned
:tags: contract, D6
:links: TST-ADP-001, REQ-PHY-001

**Do:** Write a mortar contact study.

**Compare with:** Exact line load.

**Pass:** `block` is always written. Load within 1 %.
```

```{test} fTetWild: element order
:id: TST-ADP-109
:status: approved
:tags: contract, D1
:links: TST-ADP-001, REQ-MESH-002

**Do:** Mesh a real bone.

**Compare with:** Volume of its surface.

**Pass:** Positive volume for every element.
```

```{test} PFFDTD: quiet output
:id: TST-ADP-110
:status: planned
:tags: contract, D5
:links: TST-ADP-001, REQ-RUN-002

**Do:** Run 4 s of sound.

**Compare with:** Size of the log.

**Pass:** Below 10 MB. It once reached 5.3 GB.
```

```{test} PFFDTD: speed of sound
:id: TST-ADP-111
:status: planned
:tags: contract, D5
:links: TST-ADP-001, REQ-PHY-001

**Do:** Read the speed used at 0 and 35 °C.

**Compare with:** Our air model.

**Pass:** Within 0.1 %.
```

```{test} Mitsuba: threads and meshes
:id: TST-ADP-112
:status: planned
:tags: contract, D5
:links: TST-ADP-001, REQ-VIEW-004

**Do:** Render with a limit of one core, and with a mesh from ParaView.

**Compare with:** A finished picture.

**Pass:** At least two threads are used. The mesh is read.
```

```{test} OpenSim, Kratos, and others start alone
:id: TST-ADP-113
:status: planned
:tags: contract, D2
:links: TST-ADP-001, REQ-START-002

**Do:** Start each tool in its own environment.

**Compare with:** Its version number.

**Pass:** Correct version. No clash with another tool.
```

```{test} Versions that fit together
:id: TST-ADP-114
:status: planned
:tags: contract, D4
:links: TST-ADP-001, REQ-START-002

**Do:** Install FEniCSx, PETSc, and preCICE together.

**Compare with:** The pinned versions.

**Pass:** Installs from the lock file on two clean systems.
```

```{test} ParaView: result formats
:id: TST-ADP-115
:status: approved
:tags: contract, D1
:links: TST-ADP-001, REQ-VIEW-001

**Do:** Open one result from every adapter.

**Compare with:** Known values.

**Pass:** No crash. FEniCSx results use VTKHDF, not XDMF.
```

```{test} Update of a tool
:id: TST-ADP-116
:status: planned
:tags: contract, D2
:links: TST-ADP-001, REQ-OUT-001

**Do:** Run all tests of a tool with its old and new version.

**Compare with:** The old results.

**Pass:** Every difference is listed before the update is accepted.
```

```{test} A plugin that stops
:id: TST-ADP-117
:status: planned
:tags: failure, D3
:links: TST-ADP-001, REQ-RUN-005

**Do:** Let a plugin crash, hang, and return text in place of a number.

**Compare with:** No other program.

**Pass:** The window stays open. The plugin is named.
```

```{test} Every tool's list is complete
:id: TST-TOOL-101
:status: planned
:tags: contract, D2
:links: TST-TOOL-001, REQ-TOOL-001

**Do:** List the functions and settings of each installed tool.

**Compare with:** The tool's own list. Gmsh 4.15.2 has 370 grouped functions and 719 settings.

**Pass:** Equal for every tool.
```

```{test} One function, three ways
:id: TST-TOOL-102
:status: planned
:tags: contract, D2
:links: TST-TOOL-001, REQ-TOOL-001

**Do:** Refine the same mesh with Gmsh from the window, command line, and Python.

**Compare with:** A script that uses Gmsh alone.

**Pass:** The same mesh from all four.
```

```{test} Changes from outside are noticed
:id: TST-TOOL-103
:status: planned
:tags: integration, D5
:links: TST-TOOL-002, REQ-TOOL-001

**Do:** Open a scene in Blender's own window, move a chair and delete a cup.

**Compare with:** The scene before.

**Pass:** Both changes are listed. Nothing is accepted without asking.
```

```{test} A dangerous function asks first
:id: TST-TOOL-104
:status: planned
:tags: security, D2
:links: TST-TOOL-001, REQ-OUT-004

**Do:** Call a tool function that deletes a file.

**Compare with:** A folder that must stay as it is.

**Pass:** Asked first. In a script without `--yes`, refused.
```
