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
| [OpenFOAM (ESI)](openfoam.md) | Air, heat, and particles | v2606 | v2612, files not yet available | GPL-3 | [source](https://www.openfoam.com/) | [documentation](https://doc.openfoam.com/) | [releases](https://www.openfoam.com/news/main-news/openfoam-v2612) |
| [preCICE](precice.md) | Coupling separate solvers | 3.4.0 | 3.5.0 | LGPL-3 | [source](https://github.com/precice/precice) | [documentation](https://precice.org/docs.html) | [releases](https://github.com/precice/precice/releases) |
| [SUNDIALS](sundials.md) | ODEs and circuits | 7.9.0 | 7.9.0 | BSD-3 | [source](https://github.com/LLNL/sundials) | [documentation](https://sundials.readthedocs.io/) | [releases](https://github.com/LLNL/sundials/releases) |
| [PETSc](petsc.md) | Large systems of equations | 3.25.6 | 3.26.2 | BSD-2 | [source](https://gitlab.com/petsc/petsc) | [documentation](https://petsc.org/release/) | [releases](https://petsc.org/release/changes/) |
| [PFFDTD](pffdtd.md) | Sound waves, low frequencies | Fixed commit, chosen in T8 | No releases. We fix a commit | MIT. Its sample room models have other licences | [source](https://github.com/bsxfun/pffdtd) | In the source | [releases](https://github.com/bsxfun/pffdtd/commits/main) |
| [Pyroomacoustics](pyroomacoustics.md) | Sound rays, high frequencies | 0.11.1 | 0.11.1 | MIT | [source](https://github.com/LCAV/pyroomacoustics) | [documentation](https://pyroomacoustics.readthedocs.io/) | [releases](https://github.com/LCAV/pyroomacoustics/releases) |
| [TouchSim](touchsim.md) | Touch nerves | Commit `c67860f` | No tags | MIT | [source](https://github.com/hsaal/touchsim) | [paper](https://doi.org/10.1073/pnas.1704856114) | None |
| [Mitsuba 3](mitsuba.md) | Light and realistic images | 3.10.0 | 3.10.0 | BSD-3 | [source](https://github.com/mitsuba-renderer/mitsuba3) | [documentation](https://mitsuba.readthedocs.io/) | [releases](https://github.com/mitsuba-renderer/mitsuba3/releases) |
| [Optiland](optiland.md) | Camera lenses | 0.7.1 | 0.7.1 | MIT | [source](https://github.com/optiland/optiland) | [documentation](https://optiland.readthedocs.io/) | [releases](https://github.com/optiland/optiland/releases) |
| [ParaView and VTK](paraview.md) | Results and 3D view | 6.2.1 (VTK 9.7) | 6.2.1 | BSD-3 | [source](https://github.com/Kitware/ParaView) | [documentation](https://docs.paraview.org/) | [releases](https://github.com/Kitware/ParaView/tags) |
| [Qt](qt.md) | Desktop windows | 6.12.1 | 6.12.1 | LGPL-3 | [source](https://doc.qt.io/) | In the source | [releases](https://doc.qt.io/qt-6/whatsnewqt6.html) |
| [Open CASCADE](opencascade.md) | CAD | 8.0 | 8.0.2 | LGPL-2.1 with exception | [source](https://github.com/Open-Cascade-SAS/OCCT) | [documentation](https://occt3d.com/dev/doc/overview/html/index.html) | [releases](https://github.com/Open-Cascade-SAS/OCCT/releases) |
| [fTetWild](ftetwild.md) | Volume meshes from imperfect surfaces | Commit `8118f810478e` | No releases. We fix a commit | MPL-2.0 | [source](https://github.com/wildmeshing/fTetWild) | In the source | [releases](https://github.com/wildmeshing/fTetWild/commits/master) |
| [Netgen](netgen.md) | Volume meshes from clean CAD | 6.2 | 6.2.2604 | LGPL-2.1 | [source](https://github.com/NGSolve/netgen) | [documentation](https://docu.ngsolve.org/latest/) | [releases](https://github.com/NGSolve/netgen/releases) |
| [Gmsh](gmsh.md) | Extra meshing methods | 4.15.2 | 5.0.0 on PyPI | GPL-2 or later. Version 5.0's Python package is listed as AGPL | [source](https://gmsh.info/) | [documentation](https://gmsh.info/doc/texinfo/gmsh.html) | [releases](https://gmsh.info/) |
| [Manifold](manifold.md) | Joining and cutting surfaces | 4.0.0 | 4.0.0 | Apache-2.0 | [source](https://github.com/elalish/manifold) | In the source | [releases](https://github.com/elalish/manifold/releases) |
| [OpenUSD](openusd.md) | Scenes | 26.08 | 26.11.1 | TOST-1.0, with other open licences for parts | [source](https://github.com/PixarAnimationStudios/OpenUSD) | [documentation](https://openusd.org/release/) | [releases](https://github.com/PixarAnimationStudios/OpenUSD/releases) |
| meshio, candidate | Mesh file formats | 5.3.5 | 5.3.5 | MIT | [source](https://github.com/nschloe/meshio) | [readme](https://github.com/nschloe/meshio#readme) | [releases](https://pypi.org/project/meshio/#history) |
| Assimp, candidate | Reads glTF, FBX, COLLADA | 6.0.6 | 6.0.6 | BSD-3 | [source](https://github.com/assimp/assimp) | [formats](https://github.com/assimp/assimp/blob/master/doc/Fileformats.md) | [releases](https://github.com/assimp/assimp/releases) |
| OpenVDB | Smoke and dust | 14.0.0 | 14.0.0 | Apache-2.0 | [source](https://github.com/AcademySoftwareFoundation/openvdb) | [documentation](https://www.openvdb.org/documentation/) | [releases](https://github.com/AcademySoftwareFoundation/openvdb/releases) |
| [HDF5](hdf5.md) | Results | 2.3.1 | 2.3.1 | BSD-3 | [source](https://github.com/HDFGroup/hdf5) | [documentation](https://docs.vtk.org/en/latest/) | [releases](https://github.com/HDFGroup/hdf5/releases) |
| [PyMC](pymc.md) | Fitting with uncertainty | 6.5.1 | 6.5.1 | Apache-2.0 | [source](https://github.com/pymc-devs/pymc) | [documentation](https://www.pymc.io/) | [releases](https://github.com/pymc-devs/pymc/releases) |
| [OpenSim](opensim.md) | Reference human skeleton and muscles | 4.6 | 4.6 | Apache-2.0 | [source](https://github.com/opensim-org/opensim-core) | In the source | [releases](https://github.com/opensim-org/opensim-core/releases) |
| [IPC Toolkit](ipc-toolkit.md) | Contact that prevents overlap | 1.6.2 | 1.6.2 | MIT | [source](https://github.com/ipc-sim/ipc-toolkit) | [documentation](https://ipctk.xyz/) | [releases](https://github.com/ipc-sim/ipc-toolkit/releases) |
| [Blender](blender.md) | Reading Z-Anatomy | 5.3 | 5.3 | GPL-3 | [source](https://projects.blender.org/blender/blender) | [documentation](https://docs.blender.org/manual/en/latest/) | [releases](https://www.blender.org/download/releases/) |
| [Slurm](slurm.md) | Cluster jobs | The cluster's version | Documentation is for 26.11 | GPL-2, already on the cluster | [source](https://slurm.schedmd.com/) | [documentation](https://slurm.schedmd.com/documentation.html) | [releases](https://www.schedmd.com/download-slurm/) |
| [Apptainer](apptainer.md) | Containers on clusters | 1.6.1 | 1.6.1 | BSD-3 | [source](https://github.com/apptainer/apptainer) | [documentation](https://apptainer.org/docs/) | [releases](https://github.com/apptainer/apptainer/releases) |
| [Pixi](pixi.md) | Developer and tool environments | 0.87.0 | 0.87.0 | BSD-3 | [source](https://github.com/prefix-dev/pixi) | [documentation](https://pixi.prefix.dev/) | [releases](https://github.com/prefix-dev/pixi/releases) |

## Exact releases and files

Each release page was opened and each commit was read from the project itself in December 2026.
The commit is what our build locks, because a tag can be moved.

| Tool | Release page and files | Source file | Commit |
|---|---|---|---|
| FEBio | [v4.13](https://github.com/febiosoftware/FEBio/releases/tag/v4.13) | [tar.gz](https://github.com/febiosoftware/FEBio/archive/refs/tags/v4.13.tar.gz) | `32ae206ff488` |
| Kratos | [v10.4.4](https://github.com/KratosMultiphysics/Kratos/releases/tag/v10.4.4) | [tar.gz](https://github.com/KratosMultiphysics/Kratos/archive/refs/tags/v10.4.4.tar.gz) | `4f78f8a4a9dc` |
| Project Chrono | [10.0.0](https://github.com/projectchrono/chrono/releases/tag/10.0.0) | [tar.gz](https://github.com/projectchrono/chrono/archive/refs/tags/10.0.0.tar.gz) | `9faf13dd8f11` |
| DOLFINx, planned | [v0.11.0](https://github.com/FEniCS/dolfinx/releases/tag/v0.11.0) | [tar.gz](https://github.com/FEniCS/dolfinx/archive/refs/tags/v0.11.0.tar.gz) | `8abf363ca545` |
| DOLFINx, newest | [v0.12.0](https://github.com/FEniCS/dolfinx/releases/tag/v0.12.0) | [tar.gz](https://github.com/FEniCS/dolfinx/archive/refs/tags/v0.12.0.tar.gz) | `9af07735dabc` |
| MFEM | [v4.10](https://github.com/mfem/mfem/releases/tag/v4.10) | [tar.gz](https://github.com/mfem/mfem/archive/refs/tags/v4.10.tar.gz) | `d964264cdb9a` |
| preCICE, newest | [v3.5.0](https://github.com/precice/precice/releases/tag/v3.5.0) | [tar.gz](https://github.com/precice/precice/archive/refs/tags/v3.5.0.tar.gz) | `e72f2ffe9009` |
| SUNDIALS | [v7.9.0](https://github.com/LLNL/sundials/releases/tag/v7.9.0) | [tar.gz](https://github.com/LLNL/sundials/archive/refs/tags/v7.9.0.tar.gz) | `312fc0f3684f` |
| Pyroomacoustics | [v0.11.1](https://github.com/LCAV/pyroomacoustics/releases/tag/v0.11.1) | [tar.gz](https://github.com/LCAV/pyroomacoustics/archive/refs/tags/v0.11.1.tar.gz) | `4be9befb8ec6` |
| Mitsuba 3 | [v3.10.0](https://github.com/mitsuba-renderer/mitsuba3/releases/tag/v3.10.0) | [tar.gz](https://github.com/mitsuba-renderer/mitsuba3/archive/refs/tags/v3.10.0.tar.gz) | `a000d03bd0a5` |
| Optiland | [v0.7.1](https://github.com/optiland/optiland/releases/tag/v0.7.1) | [tar.gz](https://github.com/optiland/optiland/archive/refs/tags/v0.7.1.tar.gz) | `1054a38b3c58` |
| ParaView | [v6.2.1](https://github.com/Kitware/ParaView/releases/tag/v6.2.1) | [tar.gz](https://github.com/Kitware/ParaView/archive/refs/tags/v6.2.1.tar.gz) | `5fa6e09a60ae` |
| Open CASCADE | [V8_0_2](https://github.com/Open-Cascade-SAS/OCCT/releases/tag/V8_0_2) | [tar.gz](https://github.com/Open-Cascade-SAS/OCCT/archive/refs/tags/V8_0_2.tar.gz) | `83f9abe9477a` |
| Netgen | [v6.2.2604](https://github.com/NGSolve/netgen/releases/tag/v6.2.2604) | [tar.gz](https://github.com/NGSolve/netgen/archive/refs/tags/v6.2.2604.tar.gz) | `3ee489c7d58f` |
| Manifold | [v4.0.0](https://github.com/elalish/manifold/releases/tag/v4.0.0) | [tar.gz](https://github.com/elalish/manifold/archive/refs/tags/v4.0.0.tar.gz) | `2800e3b453e4` |
| OpenUSD, newest | [v26.11.1](https://github.com/PixarAnimationStudios/OpenUSD/releases/tag/v26.11.1) | [tar.gz](https://github.com/PixarAnimationStudios/OpenUSD/archive/refs/tags/v26.11.1.tar.gz) | `96c1989167d2` |
| HDF5 | [2.3.1](https://github.com/HDFGroup/hdf5/releases/tag/2.3.1) | [tar.gz](https://github.com/HDFGroup/hdf5/archive/refs/tags/2.3.1.tar.gz) | `2bbf97eb77db` |
| PyMC | [v6.5.1](https://github.com/pymc-devs/pymc/releases/tag/v6.5.1) | [tar.gz](https://github.com/pymc-devs/pymc/archive/refs/tags/v6.5.1.tar.gz) | `fda2a3010602` |
| OpenSim | [4.6](https://github.com/opensim-org/opensim-core/releases/tag/4.6) | [tar.gz](https://github.com/opensim-org/opensim-core/archive/refs/tags/4.6.tar.gz) | `52094cc61c3e` |
| IPC Toolkit | [v1.6.2](https://github.com/ipc-sim/ipc-toolkit/releases/tag/v1.6.2) | [tar.gz](https://github.com/ipc-sim/ipc-toolkit/archive/refs/tags/v1.6.2.tar.gz) | `078cc9fd0785` |
| Apptainer | [v1.6.1](https://github.com/apptainer/apptainer/releases/tag/v1.6.1) | [tar.gz](https://github.com/apptainer/apptainer/archive/refs/tags/v1.6.1.tar.gz) | `64c8cce26d8c` |
| Pixi | [v0.87.0](https://github.com/prefix-dev/pixi/releases/tag/v0.87.0) | [tar.gz](https://github.com/prefix-dev/pixi/archive/refs/tags/v0.87.0.tar.gz) | `058c381abbe0` |
| PETSc, newest | [changes](https://petsc.org/release/changes/) | [3.26.2 tar.gz](https://web.cels.anl.gov/projects/petsc/download/release-snapshots/petsc-3.26.2.tar.gz) | Not a Git download |
| OpenFOAM | [v2612](https://www.openfoam.com/news/main-news/openfoam-v2612) | [v2612 tgz](https://dl.openfoam.com/source/v2612/OpenFOAM-v2612.tgz) | Not a Git download |
| Gmsh, newest | [gmsh.info](https://gmsh.info/) | [5.0.0 source](https://gmsh.info/src/gmsh-5.0.0-source.tgz), [Linux](https://gmsh.info/bin/Linux/gmsh-5.0.0-Linux64.tgz) | Checksums beside the files |
| Blender | [5.3 files](https://download.blender.org/release/Blender5.3/) | In that folder | Not a Git download |
| PFFDTD | No releases | [fixed commit](https://github.com/bsxfun/pffdtd/tree/aa319f6c86517cb95aabfae8656277da62c3ead5) | `aa319f6c8651` |
| fTetWild | No releases | [fixed commit](https://github.com/wildmeshing/fTetWild/tree/8118f810478e0e65a7bf2d8cecdc5e203a876e97) | `8118f810478e` |

GitHub makes the source files from the tag. They do not include Git submodules, so tools that
use them, such as ParaView, must be cloned with `--recursive`. ParaView, FEBio's libraries, and
most others come ready built from [conda-forge](https://conda-forge.org/packages/).

## Building and running our own code

| Tool | Job | Planned | Links |
|---|---|---|---|
| CMake | Builds C++ | 4.5.1, and 3.29 for FEBio and fTetWild only | [documentation](https://cmake.org/documentation/) |
| Ninja | Runs the build | 1.13.2 | [documentation](https://ninja-build.org/manual.html) |
| Eigen | Vectors, matrices, equations | 5.0.1 | [source](https://gitlab.com/libeigen/eigen), [documentation](https://libeigen.gitlab.io/) |
| Intel MKL | Fast equation solver inside FEBio | 2025.3.1 | [page](https://www.intel.com/content/www/us/en/developer/tools/oneapi/onemkl.html), [licence questions](https://www.intel.com/content/www/us/en/developer/articles/license/onemkl-license-faq.html) |
| Python | Scripts, devices, fitting | 3.13 | [documentation](https://docs.python.org/3.13/) |
| nanobind | Joins C++ and Python | 3.1.0 | [documentation](https://nanobind.readthedocs.io/) |
| NumPy | Tables of numbers in Python | 2.5.5 | [documentation](https://numpy.org/doc/stable/) |
| PyYAML | Reads YAML files | 6.0.5 | [documentation](https://pyyaml.org/wiki/PyYAMLDocumentation) |
| gRPC | Joins the GUI and engine | 1.86.1 | [documentation](https://grpc.io/docs/) |
| Pydantic | Checks settings | 2.14.4 | [documentation](https://docs.pydantic.dev/) |
| Typer | Command line | 0.30.1 | [documentation](https://typer.tiangolo.com/) |
| Podman | Builds container images | System version | [documentation](https://podman.io/docs) |
| GitHub Actions | Automatic checks | Service | [documentation](https://docs.github.com/en/actions) |

The [software register](software-register.md) lists everything, including planning and test
tools.

## Candidates, not chosen yet

| Tool | Could be used for | Links |
|---|---|---|
| Code_Aster | Hearing in 3D, second answer | [documentation](https://docaster-en-codeaster-doc-4113bb35b8213385c636b94f1536856d7f617.gitlab.io/) |
| Elmer | Hearing in 3D, fluid with viscosity | [source](https://github.com/ElmerCSC/elmerfem), [models manual](https://www.nic.funet.fi/pub/sci/physics/elmer/doc/ElmerModelsManual.pdf) |
| Steam Audio 4.8.1 | High-frequency sound, ear responses | [source](https://github.com/ValveSoftware/steam-audio), [documentation](https://valvesoftware.github.io/steam-audio/) |

## Keeping this page correct

A tool's version changes here, on its own page, and in the locked environment together.
Before each twice-yearly update, every link, licence, and version is checked again.
