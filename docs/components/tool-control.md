# Controlling every tool

The user can reach **every function and every setting** of every included tool, from the
window, the command line, and Python. This holds for meshers, solvers, renderers, viewers, and
analysis tools alike. Nothing is hidden because we did not think of a use for it. It extends
[decision 0007](../decisions/0007-expose-all-features.md) from solvers to all tools.

## Four depths

| Depth | For | What the user sees |
|---|---|---|
| Guided | Common work | A few settings, with units and safe defaults |
| Full | Experts | Every setting, under the tool's own name, with search |
| Raw | Anything else | The tool's own input file or script, edited by hand and kept |
| Own window | Tools that have one | Gmsh, Blender, or ParaView itself, opened on this project's file |

## The same function in three places

The example asks Gmsh to use another 3D method and to improve the mesh twice.

| | Change a setting | Run a function |
|---|---|---|
| Window | Tools > Tool functions > Gmsh > Settings > `Mesh.Algorithm3D` | Functions > `model.mesh.optimize`, fill in, **Run** |
| Command line | `matrix tool set gmsh Mesh.Algorithm3D=10` | `matrix tool call gmsh model.mesh.optimize --niter 2` |
| Python | `mx.tools.gmsh.options["Mesh.Algorithm3D"] = 10` | `mx.tools.gmsh.call("model.mesh.optimize", niter=2)` |

More commands:

| Command | Does |
|---|---|
| `matrix tool list` | Installed tools with versions |
| `matrix tool describe gmsh` | All its functions and settings. `--json` for other programs |
| `matrix tool search friction` | Finds a word in every tool |
| `matrix tool get gmsh Mesh.Algorithm3D` | Shows the value, the default, and who changed it |
| `matrix tool open blender` | Opens the tool's own window |
| `matrix exec gmsh -- part.step -3 -o part.msh` | Runs the tool directly, with its own arguments |

`mx.tools.gmsh.native()` gives the tool's own Python module, so scripts written for it still
work. Settings changed this way are saved with the project and with each run.

## What each tool offers, and how we list it

| Class | Tools | How the list is made | Size |
|---|---|---|---|
| Meshers | Gmsh, Netgen, fTetWild | Asked from the program | [370 functions and 719 settings in Gmsh alone](../inventories/meshers.md) |
| Tissue | FEBio | Asked from the program | [1,429 features, 3,011 settings](../inventories/febio-materials.md) |
| Whole body, structures | Chrono, Kratos, MOOSE | Chrono and Kratos from their Python modules. MOOSE prints its own list | Listed at install |
| Air | OpenFOAM | Each program lists its models. Settings come from its files | Listed at install |
| Equations, circuits | FEniCSx, MFEM, SUNDIALS, PETSc | Python modules. PETSc prints its options | Listed at install |
| Rendering | Mitsuba 3, Optiland | Its parts and their settings | [104 parts in Mitsuba](../inventories/renderers.md) |
| Sound | PFFDTD, Pyroomacoustics | Python modules, and PFFDTD's setup files | Listed at install |
| Nerves | TouchSim, NEURON | Python modules | Listed at install |
| Viewing, plotting | ParaView | Asked from the program | [242 sources, 277 filters](../inventories/paraview-features.md) |
| Scenes | OpenUSD, Blender | Python modules. Blender lists its commands | [Import commands](../inventories/renderers.md) |
| Fitting | PyMC | Python module | Listed at install |
| Joining, clusters | preCICE, Slurm | Their settings files and job options | Listed at install |

We have made the lists for the meshers, FEBio, ParaView, and Mitsuba. The others are proposed,
and trial T2 checks them.

## Rules

- **Names stay the tool's own**, so its manual and forum answers apply. See
  [naming](../interfaces/naming.md).
- **Every call is recorded**, with the tool's version, so it can be repeated.
- **Units:** guided fields carry units. Full and raw fields use the tool's own, and say so.
- **Safety:** a function that deletes files, starts other programs, or uses the network says so
  and asks first.
- **A raw change may break what we know.** If a mesh or result changes outside our commands, we
  read it again, check it, and mark what is out of date.
- **Reachable does not mean tested.** Each feature is marked Available, Tested, or Validated.

## Designs

```{spec} Every tool, every function, three ways
:id: DES-TOOL-001
:status: approved
:links: REQ-TOOL-001

Each adapter lists the functions and settings of its tool, and can call any of them. The
window, command line, and Python use that one list. Every call is recorded with the tool's
version.
```

```{spec} The tool's own window
:id: DES-TOOL-002
:status: approved
:links: REQ-TOOL-001

A tool that has a window can be opened on a copy of the project's file. When it closes, the
platform reads the file again, shows what changed, and asks before accepting it.
```
