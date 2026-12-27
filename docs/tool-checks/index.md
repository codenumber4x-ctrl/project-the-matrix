# Tool checks

Small, real runs of the outside tools, made on 27 December 2026 on one Linux computer with 4
processor cores, 15 GB of memory, and no graphics card. Look here before installing or using
a tool, so that known troubles are not met twice.

The test scripts are kept outside this repository, because it holds no code yet. Where a page
says `inputs/`, it means that separate folder.

"Works" and "works with limits" describe these small runs only. Large runs, graphics cards,
and several computers were not tested.

## What to know before using each tool

| Tool | Result | Remember |
|---|---|---|
| [FEBio](febio.md) | Limits | Volume muscle ignores its speed curve. Built-in solver is symmetric only. Set `OMP_NUM_THREADS` |
| [Project Chrono](chrono.md) | Limits | Do not use the 20-node brick. Set the contact radius. Turn off automatic step control |
| [Kratos](kratos.md) | Limits | The PyPI package has no solver for several computers |
| [MOOSE](moose.md) | Limits | Name the `block` in contact studies, or force is 54 % too high |
| [FEniCSx](fenicsx.md) | Works | Save as VTKHDF. ParaView crashed on its XDMF file |
| [MFEM](mfem.md) | Works | The Python package runs as one process only |
| [OpenFOAM](openfoam.md) | Limits | Use v2606. Files of v2612 could not be downloaded |
| [preCICE](precice.md) | Limits | Ends with code 0 even when solvers never agree, so read its record |
| [PETSc](petsc.md) | Works | 3.25.6 fits FEniCSx 0.11 and preCICE 3.4. 3.26 does not |
| [SUNDIALS](sundials.md) | Works | |
| [IPC Toolkit](ipc-toolkit.md) | Works | Distances are squared |
| [OpenSim](opensim.md) | Limits | Two different builds are both called 4.6 |
| [TouchSim](touchsim.md) | Works | No sliding force |
| [PFFDTD](pffdtd.md) | Limits | Needs repairs. Speed of sound is right only at 20 °C. Logs can reach gigabytes |
| [Pyroomacoustics](pyroomacoustics.md) | Limits | Mirror images alone give a wrong echo time. Use rays with scattering |
| [Mitsuba 3](mitsuba.md) | Limits | Hangs with one thread. Fast mode needs LLVM 18 or newer |
| [Optiland](optiland.md) | Works | Give it its own environment, because it brings another VTK |
| [Open CASCADE](opencascade.md) | Works | STEP splits shared faces. Join parts again after reading |
| [Manifold](manifold.md) | Limits | Accepts surfaces that cross themselves. Needs its own check |
| [fTetWild](ftetwild.md) | Limits | Turn on `vtk_ordering`. The mesh differs each time, so store it |
| [Netgen](netgen.md) | Limits | Glue touching parts. Element points are in another order |
| [Gmsh](gmsh.md) | Limits | Use `fragment` for touching parts, then count shared faces |
| [Blender and Z-Anatomy](blender.md) | Limits | Neighbouring parts overlap. The humerus is not closed |
| [OpenUSD](openusd.md) | Works | Stores points in single precision |
| [HDF5](hdf5.md) | Works | A wrong VTKHDF layout writes without error, so always open it once |
| [PyMC](pymc.md) | Works | Needs h5netcdf and h5py to save |
| [Slurm](slurm.md) | Works | A job stopped by its time limit can show exit code 0. Read its state |
| [Apptainer](apptainer.md) | Limits | May need `--userns` and `--unsquash` |
| [Pixi](pixi.md) | Works | |
| [Glue tools](glue-tools.md) | Works | nanobind, gRPC, Pydantic, Typer |

Eight subjects were also run in full 3D on [one sample arm](small-3d-runs.md).

ParaView 6.2.1 was used to open the results of most tools. Qt was checked with the
[compiler](../build/language-and-compatibility.md) and the [mockup](../interfaces/gui.md).

The most harmful troubles have planned tests, so that they cannot return unnoticed. See
[outside tool tests](../testing/cases/tools.md).

```{toctree}
:hidden:
:glob:

*
```
