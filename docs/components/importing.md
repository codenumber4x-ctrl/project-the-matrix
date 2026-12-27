# Importing shapes, robots, and whole environments

Import is not limited to STEP. STEP is one format, for CAD. A room or street usually comes as
OpenUSD, glTF, or FBX, and is loaded as one scene with its objects, lights, and cameras.

## Four ways to get an environment

| Way | Where | Good for |
|---|---|---|
| Starter library | Environment > Starter library | A room or street that already has physical values |
| Import a file | File > Import > Environment | A scene made in Blender, Unreal, Unity, or CAD |
| Build it | Build page, add shapes and objects | Test rooms, simple set-ups |
| Open a project | File > Open | A scene that someone else prepared |

From the command line: `matrix import street.usd --as environment`. In Python:
`project.import_file("street.usd", kind="environment")`.

## What can be loaded

| Kind | Formats | Read by |
|---|---|---|
| CAD part or assembly | STEP, IGES, BREP | Open CASCADE |
| Scan or surface | STL, OBJ, PLY, 3MF | Our importer, Assimp |
| Robot | URDF, OpenUSD | Our importer, OpenUSD |
| **Environment or scene** | OpenUSD, glTF, FBX, COLLADA | OpenUSD, Assimp |
| Blender scene | `.blend`, Alembic | Blender, separate program |
| Recorded movement | BVH, CSV, OpenUSD | Assimp, our importer, OpenUSD |
| Mesh made elsewhere | Gmsh, VTK, Abaqus, Nastran, CGNS, MED, SU2, FEBio, OpenFOAM | Gmsh, VTK, meshio, or the tool that owns the format |
| Results made elsewhere | VTK, HDF5, FEBio, and all that ParaView reads | ParaView |
| Light, sound, pictures | HDR, EXR, WAV, PNG | Mitsuba 3, our importer |
| Measurements | CSV, HDF5 | Our importer |
| Building model | IFC | Assimp reads shapes. Checked later |
| Simulator world | SDFormat, from Gazebo | Its own library. Checked later |

[Assimp](https://github.com/assimp/assimp) (BSD-3) is a proposed addition. It reads glTF, FBX,
and COLLADA without needing Blender. We have not tested it yet.

**From Unreal:** export the level as [OpenUSD](https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/LevelExporterUSD),
or as FBX. Files in Unreal's own format cannot be read by other programs.
**From Unity:** export as FBX or glTF.

## A picture scene is not yet a physical scene

A scene made for games or films holds shapes and colours. A simulation needs more. The
importer finds what is missing and helps to fill it.

| Usually missing | Needed for | What the platform does |
|---|---|---|
| Material values | Contact, heat, sound | Suggests a library material by name and look. The user confirms |
| Wall thickness, closed shapes | Solid parts, sound waves | Lists open shapes, offers thickness |
| Real size | Everything | Compares doors and chairs with usual sizes, and asks |
| Real light values | Robot eyes | Marks the lights as "for looks only" until set |
| One simple floor | Walking | Finds the floor, checks for steps and gaps |
| Which things may move | Contact | Everything is fixed until the user says otherwise |

The scene can be **looked at** at once. The check before a run stops only what truly lacks a
value, and names the object.

## Large environments

A street is loaded in pieces, with detail near the robot, as in
[world view](world-view.md). Repeated objects are stored once. The import report shows memory
use.

## Start anywhere, stop anywhere

No step needs the one before it. A user who only wants a mesh can stop there.

| To do only this | Command line | Python |
|---|---|---|
| Mesh an STL, or any other shape | `matrix mesh scan.stl -o scan.msh` | `mx.mesh("scan.stl", "scan.msh")` |
| Repair a scan | `matrix repair scan.stl -o clean.stl` | `mx.repair("scan.stl", "clean.stl")` |
| Change the format | `matrix convert room.fbx room.usda` | `mx.convert("room.fbx", "room.usda")` |
| Check a shape or mesh | `matrix check part.msh` | `mx.check("part.msh")` |
| Solve a finished input file | `matrix exec febio -- -i lift.feb` | `mx.solve("lift.feb", "febio")` |
| Look at finished results | `matrix view flow.vtu` | `mx.show("flow.vtu")` |

In the window, use **File > Work on one file**.

**Which mesher for which file:** STEP, IGES, and BREP go to Netgen. STL, OBJ, PLY, 3MF, and the
shapes in glTF, FBX, COLLADA, and OpenUSD go to fTetWild, which accepts imperfect surfaces. The
user can choose another. A surface that is open, such as a wall without thickness, must be closed
or given a thickness before a volume can be meshed. The program says so and offers both.

**Going back:** any earlier step can be changed at any time. What was made from it is marked out
of date, and nothing is deleted. Undo makes the old results fit again. Only the steps that
changed are repeated.

## What can be taken out

| Item | Formats | Cannot be kept |
|---|---|---|
| Shape | STEP, IGES, BREP, STL, OBJ, PLY, 3MF, glTF | A scan cannot become an exact CAD shape |
| Environment, with or without the robot | OpenUSD, glTF, FBX, OBJ, COLLADA, .blend | Only OpenUSD keeps our physical values |
| Mesh, with named regions | Gmsh, VTK, Abaqus, Nastran, CGNS, MED, SU2, FEBio, OpenFOAM | STL keeps only the surface |
| Results | VTK, HDF5, CSV, moving OpenUSD or glTF | CSV and glTF keep a part of the values |
| Pictures, film, sound | OpenEXR, PNG, MP4, WAV | PNG and MP4 hold no true light values |
| Solver input | FEBio, OpenFOAM, Kratos, MOOSE, and the other tools' own files | Coupling between solvers |

CGNS, MED, SU2, and Nastran need the optional Gmsh pack or meshio, which is a candidate. Reading
Abaqus files needs meshio. The
round trip of every format is a planned test, not a proven fact.

## Designs

```{spec} One step on one file
:id: DES-OPEN-001
:status: approved
:links: REQ-OPEN-001

Import, repair, mesh, solve, and view each work on a file without a project. In a project, a
change marks later items out of date and never deletes them.
```

```{spec} Exporters for every kind of item
:id: DES-OPEN-002
:status: approved
:links: REQ-OPEN-002

Shapes, environments, meshes, results, and solver cases each have an exporter. Named regions are
kept where the format allows. A report lists what was lost and which private items were left out.
```

```{spec} Whole environments from common formats
:id: DES-IMP-001
:status: approved
:links: REQ-IMP-004, REQ-ENV-001

Every scene format is changed into one OpenUSD layer, with the original kept. Hierarchy,
sizes, looks, lights, and cameras are kept where the file has them. A report lists what was
read, changed, lost, and what is still missing for each kind of physics.
```
