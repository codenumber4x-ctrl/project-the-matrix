# Links and releases for the whole stack

Every tool on one page, checked on 27 December 2026. "Planned" is what we intend to use, and
"newest" is what its makers have released. They differ when a tool must match others or is
not packaged yet.

## Main tools

| Tool | Job | Planned | Newest | Licence | Source | Documentation | Releases |
|---|---|---|---|---|---|---|---|
| [FEBio](febio.md) | Tissue mechanics | 4.13 | 4.13 | MIT source. Website downloads cannot be redistributed, so we build from source | [source](https://github.com/febiosoftware/FEBio) | [documentation](https://help.febio.org/) | [releases](https://github.com/febiosoftware/FEBio/releases) |
| [Kratos Multiphysics](kratos.md) | Structures and fluid-structure interaction | 10.4.4 | 10.4.4 | BSD-4 core. Each application has its own licence file | [source](https://github.com/KratosMultiphysics/Kratos) | [documentation](https://kratosmultiphysics.github.io/Kratos/) | [releases](https://github.com/KratosMultiphysics/Kratos/releases) |
| [MOOSE](moose.md) | Candidate for contact on clusters | Dated, fixed in T5 | 2026-09-25 | LGPL-2.1 | [source](https://github.com/idaholab/moose) | [documentation](https://mooseframework.inl.gov/) | [releases](https://github.com/idaholab/moose/tags) |
| [Project Chrono](chrono.md) | Whole-body motion | 10.0.0 | 10.0.0 | BSD-3 | [source](https://github.com/projectchrono/chrono) | [documentation](https://api.projectchrono.org/) | [releases](https://github.com/projectchrono/chrono/releases) |
| [FEniCSx (DOLFINx)](fenicsx.md) | User-written PDEs and heat | 0.11 | 0.12.0 | LGPL-3 | [source](https://github.com/FEniCS/dolfinx) | [documentation](https://docs.fenicsproject.org/) | [releases](https://github.com/FEniCS/dolfinx/releases) |
| [MFEM](mfem.md) | Large custom PDEs | 4.10 | 4.10 | BSD-3 | [source](https://github.com/mfem/mfem) | [documentation](https://mfem.org/) | [releases](https://github.com/mfem/mfem/releases) |
| [OpenFOAM (ESI)](openfoam.md) | Air, heat, and particles | v2612 | v2612 | GPL-3 | [source](https://www.openfoam.com/) | [documentation](https://doc.openfoam.com/) | [releases](https://www.openfoam.com/news/main-news/openfoam-v2612) |
| [preCICE](precice.md) | Coupling separate solvers | 3.5.0 | 3.5.0 | LGPL-3 | [source](https://github.com/precice/precice) | [documentation](https://precice.org/docs.html) | [releases](https://github.com/precice/precice/releases) |
| [SUNDIALS](sundials.md) | ODEs and circuits | 7.9.0 | 7.9.0 | BSD-3 | [source](https://github.com/LLNL/sundials) | [documentation](https://sundials.readthedocs.io/) | [releases](https://github.com/LLNL/sundials/releases) |
| [PETSc](petsc.md) | Large systems of equations | 3.26.2 | 3.26.2 | BSD-2 | [source](https://gitlab.com/petsc/petsc) | [documentation](https://petsc.org/release/) | [releases](https://petsc.org/release/changes/) |
| [PFFDTD](pffdtd.md) | Sound waves, low frequencies | Fixed commit, chosen in T8 | No releases. We fix a commit | MIT. Its sample room models have other licences | [source](https://github.com/bsxfun/pffdtd) | In the source | [releases](https://github.com/bsxfun/pffdtd/commits/main) |
| [Pyroomacoustics](pyroomacoustics.md) | Sound rays, high frequencies | 0.11.1 | 0.11.1 | MIT | [source](https://github.com/LCAV/pyroomacoustics) | [documentation](https://pyroomacoustics.readthedocs.io/) | [releases](https://github.com/LCAV/pyroomacoustics/releases) |
| [Mitsuba 3](mitsuba.md) | Light and realistic images | 3.10.0 | 3.10.0 | BSD-3 | [source](https://github.com/mitsuba-renderer/mitsuba3) | [documentation](https://mitsuba.readthedocs.io/) | [releases](https://github.com/mitsuba-renderer/mitsuba3/releases) |
| [Optiland](optiland.md) | Camera lenses | 0.7.1 | 0.7.1 | MIT | [source](https://github.com/optiland/optiland) | [documentation](https://optiland.readthedocs.io/) | [releases](https://github.com/optiland/optiland/releases) |
| [ParaView and VTK](paraview.md) | Results and 3D view | 6.2.1 (VTK 9.7) | 6.2.1 | BSD-3 | [source](https://github.com/Kitware/ParaView) | [documentation](https://docs.paraview.org/) | [releases](https://github.com/Kitware/ParaView/tags) |
| [Qt](qt.md) | Desktop windows | The version ParaView 6.2 is built with, fixed in T1 | 6.12.1 | LGPL-3 | [source](https://doc.qt.io/) | In the source | [releases](https://doc.qt.io/qt-6/whatsnewqt6.html) |
| [Open CASCADE](opencascade.md) | CAD | 8.0 | 8.0.2 | LGPL-2.1 with exception | [source](https://github.com/Open-Cascade-SAS/OCCT) | [documentation](https://occt3d.com/dev/doc/overview/html/index.html) | [releases](https://github.com/Open-Cascade-SAS/OCCT/releases) |
| [fTetWild](ftetwild.md) | Volume meshes from imperfect surfaces | Fixed commit, wrapper 0.4.2 | No releases. We fix a commit | MPL-2.0 | [source](https://github.com/wildmeshing/fTetWild) | In the source | [releases](https://github.com/wildmeshing/fTetWild/commits/master) |
| [Netgen](netgen.md) | Volume meshes from clean CAD | 6.2 | 6.2.2604 | LGPL-2.1 | [source](https://github.com/NGSolve/netgen) | [documentation](https://docu.ngsolve.org/latest/) | [releases](https://github.com/NGSolve/netgen/releases) |
| [Gmsh](gmsh.md) | Extra meshing methods | 4.15.2 | 5.0.0 on PyPI | GPL-2 or later. Version 5.0's Python package is listed as AGPL | [source](https://gmsh.info/) | [documentation](https://gmsh.info/doc/texinfo/gmsh.html) | [releases](https://gmsh.info/) |
| [Manifold](manifold.md) | Joining and cutting surfaces | 4.0.0 | 4.0.0 | Apache-2.0 | [source](https://github.com/elalish/manifold) | In the source | [releases](https://github.com/elalish/manifold/releases) |
| [OpenUSD](openusd.md) | Scenes | 26.08 | 26.11.1 | TOST-1.0, with other open licences for parts | [source](https://github.com/PixarAnimationStudios/OpenUSD) | [documentation](https://openusd.org/release/) | [releases](https://github.com/PixarAnimationStudios/OpenUSD/releases) |
| [HDF5](hdf5.md) | Results | 2.3.1 | 2.3.1 | BSD-3 | [source](https://github.com/HDFGroup/hdf5) | [documentation](https://docs.vtk.org/en/latest/) | [releases](https://github.com/HDFGroup/hdf5/releases) |
| [PyMC](pymc.md) | Fitting with uncertainty | 6.5.1 | 6.5.1 | Apache-2.0 | [source](https://github.com/pymc-devs/pymc) | [documentation](https://www.pymc.io/) | [releases](https://github.com/pymc-devs/pymc/releases) |
| [OpenSim](opensim.md) | Reference human skeleton and muscles | 4.6 | 4.6 | Apache-2.0 | [source](https://github.com/opensim-org/opensim-core) | In the source | [releases](https://github.com/opensim-org/opensim-core/releases) |
| [IPC Toolkit](ipc-toolkit.md) | Contact that prevents overlap | 1.6.2 | 1.6.2 | MIT | [source](https://github.com/ipc-sim/ipc-toolkit) | [documentation](https://ipctk.xyz/) | [releases](https://github.com/ipc-sim/ipc-toolkit/releases) |
| [Blender](blender.md) | Reading Z-Anatomy | 5.3 | 5.3 | GPL-3 | [source](https://projects.blender.org/blender/blender) | [documentation](https://docs.blender.org/manual/en/latest/) | [releases](https://www.blender.org/download/releases/) |
| [Slurm](slurm.md) | Cluster jobs | The cluster's version | Documentation is for 26.11 | GPL-2, already on the cluster | [source](https://slurm.schedmd.com/) | [documentation](https://slurm.schedmd.com/documentation.html) | [releases](https://www.schedmd.com/download-slurm/) |
| [Apptainer](apptainer.md) | Containers on clusters | 1.6.1 | 1.6.1 | BSD-3 | [source](https://github.com/apptainer/apptainer) | [documentation](https://apptainer.org/docs/) | [releases](https://github.com/apptainer/apptainer/releases) |
| [Pixi](pixi.md) | Developer and tool environments | 0.87.0 | 0.87.0 | BSD-3 | [source](https://github.com/prefix-dev/pixi) | [documentation](https://pixi.prefix.dev/) | [releases](https://github.com/prefix-dev/pixi/releases) |

## Building and running our own code

| Tool | Job | Planned | Links |
|---|---|---|---|
| CMake | Builds C++ | 4.5.2 | [documentation](https://cmake.org/documentation/) |
| Ninja | Runs the build | 1.13.2 | [documentation](https://ninja-build.org/manual.html) |
| Python | Scripts, devices, fitting | 3.13 | [documentation](https://docs.python.org/3.13/) |
| nanobind | Joins C++ and Python | 3.1.0 | [documentation](https://nanobind.readthedocs.io/) |
| gRPC | Joins the GUI and engine | 1.86.1 | [documentation](https://grpc.io/docs/) |
| Pydantic | Checks settings | 2.14.4 | [documentation](https://docs.pydantic.dev/) |
| Typer | Command line | 0.30.1 | [documentation](https://typer.tiangolo.com/) |
| Podman | Builds container images | System version | [documentation](https://podman.io/docs) |
| GitHub Actions | Automatic checks | Service | [documentation](https://docs.github.com/en/actions) |

Testing tools are in the [test plan](../testing/test-plan.md), and planning tools in
[planning tools](../planning-tools.md).

## Candidates, not chosen yet

| Tool | Could be used for | Links |
|---|---|---|
| Steam Audio 4.8.1 | High-frequency sound, ear responses | [source](https://github.com/ValveSoftware/steam-audio), [documentation](https://valvesoftware.github.io/steam-audio/) |
| Elmer | Magnetic fields in motors | [source](https://github.com/ElmerCSC/elmerfem) |
| PyBaMM | Batteries | [source](https://github.com/pybamm-team/PyBaMM) |

## Keeping this page correct

A tool's version changes here, on its own page, and in the locked environment together.
Before each twice-yearly update, every link, licence, and version is checked again.
