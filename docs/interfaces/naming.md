# Names

A person who knows Blender, ANSYS, or ParaView should find the word they expect. So we use
established names, and invent one only when none exists.

## Rules

1. **A tool's own feature keeps its own name**, exactly as the tool writes it. FEBio's
   `sliding-elastic` stays `sliding-elastic`. Our explanation stands beside it.
2. **Our own windows and buttons use the common word** in simulation and 3D programs.
3. **One word for one thing** everywhere: window, command line, Python, and documents.
4. **Commands are verbs, objects are nouns.** `matrix run lift`, not `matrix lift-runner`.
5. **Python follows [PEP 8](https://peps.python.org/pep-0008/)**: `make_mesh`, `SkinSensor`.
   Command-line options look like `--max-change`.
6. **A plain explanation is always one hover away**, so a common but technical word is allowed.
7. **Scene names follow OpenUSD.** Ours start with `matrix:`.

## Names we use

| Thing | Our name | Also called this in |
|---|---|---|
| List of parts | Outline | ANSYS Outline, Blender Outliner |
| Settings of the selected item | Details | ANSYS, Unreal |
| List of filters on a result | Pipeline Browser | ParaView |
| Pages at the top | Pages | DaVinci Resolve. Blender calls them workspaces |
| Holds | Boundary conditions | FEBio, ANSYS, COMSOL |
| Loads | Loads | FEBio, ANSYS |
| A set of steps to calculate | Study | COMSOL |
| Make a mesh | Generate mesh | ANSYS |
| Fix shapes | Repair geometry | ANSYS, CAD programs |
| Repeat with finer meshes | Mesh convergence | Common in FEA |
| Repeat with other values | Parameter sweep | COMSOL. FEBio: parameter sweep |
| Physics that affect each other | Coupling | preCICE |
| Surface of one value | Contour | ParaView |
| Cut a result open | Clip, Slice | ParaView |
| Values along a line | Plot Over Line | ParaView |
| Lines along a flow | Stream Tracer | ParaView |
| Picture, film | Render image, Render animation | Blender |
| Light from a picture of the sky | Environment light | Mitsuba, Blender |
| Ready-made objects | Starter library | Blender calls it an asset library |
| A value with a name | Parameter | ANSYS, COMSOL |
| Leave an item out without deleting it | Suppress | ANSYS |
| Axes of a part | Local axes | ANSYS: Coordinate System |
| Read a changed file again | Refresh from file | ANSYS: Refresh |
| A value followed during a run | Live value | COMSOL: Probe |
| Points above a limit | Find by value | ParaView: Find Data |
| Camera and look kept by name | Saved view | ANSYS: Manage Views |
| Recorded steps | Macro | ParaView |
| Move, turn, size | Move, Rotate, Scale | Blender, Unreal |

## Names of our own

No common word fits these, so each is explained in the [glossary](../glossary.md): World page,
detail level, rule (the user's own controller), branch of a run, and zone.

## Design

```{spec} Established names
:id: DES-GUI-005
:status: proposed
:links: REQ-START-005

A checked list holds each label and its meaning. The window, command line, Python, and help
read from it. A test fails when a label is missing from the list, or a tool's feature is shown
under another name.
```
