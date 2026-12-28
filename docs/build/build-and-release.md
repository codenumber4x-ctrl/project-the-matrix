# Build and release

Versions and steps. The developer steps are in use. Packs, containers, and releases are planned.

## Base versions

We follow the [VFX Reference Platform](https://vfxplatform.com/), a yearly list of versions
that work together, used by graphics software. Our base is its 2027 list.

| Item | Version |
|---|---|
| C++ | C++20, GCC 14.4 |
| Python | 3.13 |
| Lowest glibc | 2.34 |
| Qt | 6.12.1. The list gives 6.8, but ParaView 6.2 needs 6.9 or newer |
| CMake, Ninja | 4.5.1, 1.13.2. CMake 3.29 for building FEBio and fTetWild only |
| Pixi | 0.87.0 |
| nanobind, gRPC | 3.1.0, 1.86.1 |
| Pydantic, Typer | 2.14.4, 0.30.1 |
| PETSc, OpenMPI | 3.25.6, 5.0.11, as installed with DOLFINx |

The compiler, build commands, and each tool's needs are in
[languages and compatibility](language-and-compatibility.md).

Versions are updated as one set twice a year, never one at a time.

## Systems

| System | Plan |
|---|---|
| Linux | Full platform. Tested on current Ubuntu LTS and a Red Hat-type system |
| [WSL2](https://learn.microsoft.com/en-us/windows/wsl/) | Same Linux package. The NVIDIA driver is installed in Windows only |
| Cluster | Engine and solvers in an [Apptainer](https://apptainer.org/docs/) image |
| macOS, native Windows | Later |

## Packs

| Pack | Contains | Installed |
|---|---|---|
| Core | Desktop, command line, Python, ParaView, CAD, meshing, ODE solver | By the installer |
| Standard | FEBio, Chrono, FEniCSx, preCICE, sound, light, fitting | Offered at first start |
| Large | Kratos, MFEM, MOOSE if chosen | On request |
| GPL | OpenFOAM, Gmsh, Blender | On request, separate download |
| Private | A company's own plugins | From a local file |

FEBio, Kratos, and OpenFOAM v2606 are not on conda-forge in the form we need, so we build
and host packages for them.

## Developer steps

Install Git and [Pixi](https://pixi.prefix.dev/), get the source, then run in its folder:

| Step | Command | What it does |
|---|---|---|
| 1 | `pixi install` | Gets the exact compiler, libraries, and Python |
| 2 | `pixi run -e tools ftetwild` | Builds the mesher into `.tools/`, once |
| 3 | `pixi run -e tools febio` | Builds the tissue solver into `.tools/`, once. This takes long |
| 4 | `bash packaging/anatomy/fetch_bodyparts3d.sh` | Downloads real shapes for the tests into `.anatomy/`, 137 MB |
| 5 | `pixi run test` | Builds our code and runs its tests |
| 6 | `pixi run matrix doctor` | Shows whether everything is here. `pixi run matrix` runs the program |

- `MATRIX_TOOLS` names another folder where the program looks for the tools, and `MATRIX_ANATOMY`
  another folder for the shapes. Tools are never taken from the folder you work in, because a folder
  from someone else could hold a harmful program.
- `.tools/`, `.anatomy/`, `build/`, and results in `runs/` never enter Git.
- The steps are the same on Linux and WSL2. Only Linux has been tried.
- The window needs `pixi run -e window build-window`, and starts with `pixi run -e window window`. Qt and
  ParaView take 4 GB. All commands work without them, except pictures and files that ParaView writes.
- The tests also need `strace`, `xvfb`, and `pixi install -e window`.

## What users do

Users will not build anything. `matrix install febio` will download our ready package. This is
planned and does not exist yet.

## Containers

| Image | Tool | For |
|---|---|---|
| Build | Podman or Docker | Automatic builds |
| Engine | Apptainer | Clusters |
| Test cluster | Podman or Docker | A small Slurm for tests |

The MPI inside a cluster image must match the cluster's own. `matrix doctor` checks this.
The desktop application is not run from a container.

## Automatic checks

The first two run now, and the night runs the long tests and the memory checks. The rest is planned.

| Trigger | Runs |
|---|---|
| Push | Format, build, all tests except the long ones, the window without its speed limit, documents |
| Pull request | Contract, small reference problems, GUI, licence and secret scan |
| Night | All reference problems, coupling, containers, GPU |
| Week | Cluster, speed, failure, validation |
| Release | Everything, clean installs, signed packages, list of contents |

## Branches and commits

- `main` always builds. Changes arrive through reviewed pull requests.
- Branches: `feature/`, `fix/`, `adapter/`, `docs/`, and `release/x.y`.
- One change per commit, such as `feat(mesh): add wall layers`.
- A requirement, its design, code, and tests carry the same linked IDs.

## Licences

| Type | How we use it |
|---|---|
| MIT, BSD, Apache | May be linked and shipped |
| LGPL (Qt, Open CASCADE, preCICE) | Linked as replaceable libraries |
| GPL, AGPL (OpenFOAM, Gmsh, Blender) | Separate programs, in their own download |
| BSD-4 (Kratos) | Separate program. Its notice must be shown, and it conflicts with GPL |
| Intel MKL, Intel Simplified Software License | Not open source, but may be passed on. Used only inside the FEBio program, which also works without it |
| Z-Anatomy, CC BY-SA 4.0 | Its own download, with credit, outside our code |
| BodyParts3D, CC BY 4.0 | Its own download for tests, with credit, outside our code |

A lawyer should review this before the first public release.
