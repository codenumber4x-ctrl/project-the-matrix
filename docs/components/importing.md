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
| Mesh made elsewhere | Gmsh, VTK, FEBio, OpenFOAM | The tool that owns the format |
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

## Designs

```{spec} Whole environments from common formats
:id: DES-IMP-001
:status: proposed
:links: REQ-IMP-004, REQ-ENV-001

Every scene format is changed into one OpenUSD layer, with the original kept. Hierarchy,
sizes, looks, lights, and cameras are kept where the file has them. A report lists what was
read, changed, lost, and what is still missing for each kind of physics.
```
