# Software register

Every piece of software we use or plan to use, for any purpose. A tool is added here in the
same commit that first uses it. Checked on 27 December 2026.

**Use now:** the project is still in requirements and design, so most entries are plans.

| Mark | Meaning |
|---|---|
| In use | Already used for the documents, mockup, or checks |
| Planned | Chosen for the program, not used in it yet |
| Candidate | Still being compared |

| Goes to the user? | Meaning |
|---|---|
| Yes | Inside the program or one of its packs |
| No | Only we need it |

## Writing and viewing the plan

| Software | Used for | Version | Licence | State | To the user? |
|---|---|---|---|---|---|
| Git, GitHub | History, sharing, tasks | Git 2.43, service | GPL-2, service | In use | No |
| Markdown, MyST | Format of all pages | myst-parser 5.2.1 | MIT | In use | No |
| Sphinx | Builds the manual | 9.1.0, for Python 3.12 | BSD-2 | In use | Its output, later |
| Furo | Look and menu of the manual | 2025.12.19 | MIT | In use | Its output, later |
| Sphinx-Needs | Links requirements, designs, tests | 9.4.0 | MIT | In use | No |
| Mermaid | Charts written as text | Service on GitHub; sphinxcontrib-mermaid 2.1.1 | MIT, BSD-2 | In use | No |
| LikeC4, on Node.js | Clickable system map | 1.62.0, Node 22 | MIT | In use | No |
| Web browser | Reading the manual, map, and mockup page | Any | Various | In use | No |
| Playwright, Chromium | Checks that pages and charts really appear | Preinstalled | Apache-2.0, BSD-3 | In use | No |

## Designing the GUI

| Software | Used for | Version | Licence | State | To the user? |
|---|---|---|---|---|---|
| Qt Widgets Designer | Drawing windows without code, as `.ui` files | 6.12.1 | GPL-3 with exception; its files are ours | In use | No |
| PySide6 | Turns `.ui` files into pictures | 6.12.1 | LGPL-3 | In use | Maybe, for Python panels |
| VTK, from ParaView | Sample 3D pictures | 9.7.2 | BSD-3 | In use | Yes |
| Pillow | Saves the pictures | 13.0.0 | MIT-CMU | In use | No |
| Xvfb | A screen for computers without one | System package | MIT | In use | No |
| Inter | Font | System package | OFL-1.1 | In use | Yes |
| Penpot, Figma | Drawing only; cannot become the real GUI | Not used | MPL-2.0, paid | Not chosen | No |

## Building the program

| Software | Used for | Version | Licence | State | To the user? |
|---|---|---|---|---|---|
| Pixi, micromamba | Install exact versions of everything | 0.87.0, 2.3.3 | BSD-3 | In use for checks | Pixi, yes |
| conda-forge | Source of ready-built packages | Service | Per package | In use for checks | Yes |
| GCC | Main C++ compiler | 14.4.0 | GPL-3 with exception | In use for checks | Its small libraries |
| Clang, clang-tidy, clang-format | Second compiler, style | 23.1 | Apache-2.0 | Planned | No |
| CMake, Ninja, ccache | Describe, run, and shorten builds | 4.5.1, 1.13.2, 4.14.4 | BSD-3, Apache-2.0, GPL-3 | In use for checks | No |
| Python | Scripts, devices, fitting | 3.13 | PSF | In use | Yes |
| nanobind | Joins C++ and Python | 3.1.0 | BSD-3 | Planned | Yes |
| gRPC | Window and engine talk | 1.86.1 | Apache-2.0 | Planned | Yes |
| Pydantic, Typer | Settings, command line | 2.14.4, 0.30.1 | MIT | Planned | Yes |
| Podman or Docker, Apptainer | Containers | System, 1.6.1 | Apache-2.0, BSD-3 | Planned | Apptainer image |
| GitHub Actions | Automatic checks | Service | Service | Planned | No |

## Inside the program

Links, commits, and files are in [links and releases](links-and-releases.md).

| Software | Used for | Version | Licence | State | To the user? |
|---|---|---|---|---|---|
| Qt | Windows, menus, forms | 6.12.1 | LGPL-3 | Planned | Core |
| ParaView, VTK | 3D view, plots, filters | 6.2.1, 9.7 | BSD-3 | Planned | Core |
| Open CASCADE, Manifold | CAD, joining and cutting | 8.0.2, 4.0.0 | LGPL-2.1, Apache-2.0 | Planned | Core |
| fTetWild, Netgen | Meshes | Fixed commit, 6.2 | MPL-2.0, LGPL-2.1 | Planned | Core |
| Gmsh | More mesh methods | 4.15.2 | GPL-2 | Planned | GPL pack |
| OpenUSD | Scenes | 26.08 | TOST-1.0 | Planned | Core |
| OpenVDB | Smoke and dust | 14.0.0 | Apache-2.0 | Planned | Core |
| meshio | Reads and writes mesh files | 5.3.5 | MIT | Candidate, not tested | Core |
| PyYAML | Reads the code design files | 6.0.5 | MIT | Planning only | No |
| Assimp | Reads glTF, FBX, COLLADA, and more | 6.0.6 | BSD-3 | Candidate, not tested | Core |
| HDF5 | Results | 2.3.1 | BSD-3 | Planned | Core |
| FEBio | Muscle, tissue, contact | 4.13 | MIT | Planned | Standard pack |
| Project Chrono | Whole body | 10.0.0 | BSD-3 | Planned | Standard pack |
| FEniCSx | Own PDEs, heat | 0.11 | LGPL-3 | Planned | Standard pack |
| preCICE | Joins solvers | 3.4.0 | LGPL-3 | Planned | Standard pack |
| SUNDIALS | Circuits, activation, fatigue | 7.9.0 | BSD-3 | Planned | Core |
| PETSc | Large equation systems | 3.25.6 | BSD-2 | Planned | Standard pack |
| TouchSim | Touch nerves | 0.1.2, fixed commit | MIT | Planned | Standard pack |
| NEURON | Networks of model neurons | 9.0.2 | BSD-3 | Candidate | Optional |
| Pyroomacoustics, PFFDTD | Sound | 0.11.1, fixed commit | MIT | Planned | Standard pack |
| Mitsuba 3, Optiland | Images, lenses | 3.10.0, 0.7.1 | BSD-3, MIT | Planned | Standard pack |
| PyMC | Fitting | 6.5.1 | Apache-2.0 | Planned | Standard pack |
| Kratos | Structures, flow with structures | 10.4.4 | BSD-4 | Planned | Large pack |
| MFEM | Large PDEs | 4.8 | BSD-3 | Planned | Large pack |
| MOOSE | Contact on clusters | Set in T5 | LGPL-2.1 | Candidate | Large pack |
| OpenFOAM | Air, heat, dust | v2606 | GPL-3 | Planned | GPL pack |
| Blender | Reads Z-Anatomy | 5.3 | GPL-3 | Planned | GPL pack |
| Steam Audio, IPC Toolkit | Sound rays, contact | 4.8.1, 1.6.2 | Apache-2.0, MIT | Candidate | Not decided |

## Testing

| Software | Used for | Version | Licence | State | To the user? |
|---|---|---|---|---|---|
| Catch2, CTest | C++ tests | 3.16.1, with CMake | BSL-1.0, BSD-3 | In use for checks | No |
| FLIP | Comparing renders with photographs | 1.7 | BSD-3 | Planned | Optional |
| Sanitizers | Memory errors | With GCC | GPL-3 with exception | In use for checks | No |
| Others: pytest, Hypothesis, Qt Test, ReFrame, Ruff, and more | See the [test plan](../testing/test-plan.md) | Listed there | Listed there | Planned | No |
| OpenSim | Reference arm and muscle values | 4.6 | Apache-2.0 | Planned | No |

## Data and models

| Item | Used for | Licence | Rule |
|---|---|---|---|
| Z-Anatomy | Reference body | CC BY-SA 4.0 | Credit it, and keep it and its copies outside our code. No inner-ear or kidney models |
| Poly Haven, ambientCG | Starter library: shapes, textures, light | CC0 | Check each item. Record its source |
| RGL materials, refractiveindex.info | Optical values | CC0, unless noted | Record the source with each value |
| [Published muscle data](../references/muscle-data.md) | Judging the first deliverable | Per paper | Record the source with each value |

## Small libraries found while testing

| Software | Why it is needed |
|---|---|
| `libxml2-devel` | ParaView's build files ask for it, but its package does not bring it |
| `libegl1` | PySide6 will not start without it on Ubuntu |
| glibc 2.34 or newer | Lowest system our packages run on |
