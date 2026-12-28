# The Matrix: master plan

Status: **approved as a starting point** by the project owner on 27 December 2026. Code has begun and
follows this plan. A change to the plan is suggested first, as a `proposed`
[decision](decisions/index.md), and counts only when the owner accepts it.

## What it is

An open-source desktop platform for simulating any robot in any environment: import or
build a model, mesh it, set up the physics, solve, and explore the results. It has a GUI,
a command line, and a Python interface, and runs on a laptop or a cluster. It is offline
simulation, not real time.

It joins four kinds of program in one: a physics engine that solves how bodies bend, touch,
and move; a renderer that makes near-real pictures; a graphics view to build and explore
scenes; and a simulation platform that sets up, runs, and compares studies. Whole environments
are loaded, seen, and solved, not only single parts.

## Coverage list

Nothing leaves this list without the project owner's decision.

1. Any robot, any actuator, any environment
2. CAD, scans, repair, meshing, mesh quality
3. Flexible multibody FEA, soft tissue, contact, impact (no MuJoCo-style models)
4. Internal and external flow, heat, particles
5. Sound, light, cameras
6. Sensors, circuits, controllers, actuators
7. Custom PDEs and ODEs, and fitting their parameters to data
8. Physics solved alone, in sequence, or coupled
9. Simple to advanced models
10. Post-processing, photorealistic rendering, audio
11. Desktop GUI, CLI, Python, configuration files
12. Laptop, cluster, Slurm, GPU, resource checks
13. Plugins, bundling, licences, builds, containers
14. Testing, CI/CD, traceability, documentation
15. Case studies and references
16. World view: the robot steps through a realistic room or street, sees, hears, feels, and
    reacts
17. Human hearing as a full test case, from sound at the outer ear to nerve signals, on true anatomy, as in
    [decision 0026](decisions/0026-inner-ear-as-a-test-case.md)

**Current focus:** a human-like body with human-like muscles, so results can be compared
with the many published human measurements. Motors, batteries, and ROS come later. See
[decision 0016](decisions/0016-human-first.md). Work starts with the whole Z-Anatomy body, as in
[decision 0020](decisions/0020-whole-body-first.md).

## Main parts

| Part | Job |
|---|---|
| Desktop app | Native GUI, proposed on top of ParaView and Qt |
| CLI and Python | The same functions without the GUI |
| Core | Project data, commands, units, validation |
| Engine | Studies, jobs, coupling, preflight checks |
| Adapters | Connect each external tool and expose all its features |
| Devices | Sensors, actuators, circuits, touch and motor nerves, user computation between them |
| Plugins | Extensions, including private ones |

We build these parts. Solvers, meshers, and renderers are existing tools, installed as
separate packages and listed in [external tools](tools/index.md). We use them [as they
are](decisions/0022-dependencies-unchanged.md), and never change their source.

## From opening the platform to the final result

| Step | What the user does | What the platform does | Main tools | Design |
|---|---|---|---|---|
| 1 Open | Starts `matrix`, opens a project | Checks files and tools | Qt, ParaView | [GUI](interfaces/gui.md), [files](architecture/data-and-files.md) |
| 2 Import | Loads CAD, a scan, a robot, or a whole environment | Keeps the original, records units | Open CASCADE, OpenUSD | [Importing](components/importing.md) |
| 3 Repair | Reviews problems | Fixes and measures each change | Manifold, fTetWild | [Geometry](components/geometry-and-meshing.md) |
| 4 Mesh | Chooses detail | Makes a mesh for each physics, checks quality | fTetWild, Netgen | [Geometry](components/geometry-and-meshing.md) |
| 5 Physics | Assigns materials and conditions | Shows every feature of each solver | FEBio, Chrono, Kratos, OpenFOAM | [Mechanics](components/mechanics.md), [flow and heat](components/flow-heat-particles.md) |
| 6 Own equations | Writes a PDE or ODE | Checks and solves it | FEniCSx, SUNDIALS | [Equations](components/equations-and-fitting.md) |
| 7 Devices | Places sensors and actuators | Models field to signal, and command to force | SUNDIALS, FMI, TouchSim | [Devices](components/devices.md), [nerves](components/nerves.md) |
| 8 Environment | Loads or builds a room or street, adds sounds and lights | Gives surfaces physical properties | OpenUSD | [Sound](components/acoustics.md), [light](components/light-and-rendering.md) |
| 9 Run | Chooses laptop or cluster | Checks resources, runs, saves progress | preCICE, Slurm | [Jobs](architecture/jobs-and-clusters.md) |
| 10 Explore | Views, plots, listens | Shows results and balance checks | ParaView | [Results](components/visualisation.md) |
| 11 World | Steps the robot through a room or street | Moves body, senses, and commands together | Our engine, ParaView, Mitsuba 3 | [World view](components/world-view.md) |
| 12 Render | Sets cameras and light | Makes realistic images from the results | Mitsuba 3 | [Light](components/light-and-rendering.md) |
| 13 Fit | Loads measurements | Finds parameters and their uncertainty | PyMC | [Equations](components/equations-and-fitting.md) |
| 14 Export | Shares results or the project | Records how each result was made | HDF5 | [Results](components/visualisation.md) |

## Where each subject is planned

| Subject | Page |
|---|---|
| What the platform must do | [User journey](requirements/user-journey.md) |
| What the software must do, and the first deliverable | [First deliverable](first-deliverable.md) |
| What happens where, when, and why | [Program flow](architecture/program-flow.md) |
| Every feature of FEBio | [Materials](inventories/febio-materials.md), [conditions](inventories/febio-conditions.md), [solving and outputs](inventories/febio-solving.md) |
| Every feature of ParaView | [ParaView features](inventories/paraview-features.md) |
| C++, compiler, build scripts, what fits together | [Languages and compatibility](build/language-and-compatibility.md) |
| All software, for any purpose | [Software register](tools/software-register.md) |
| What happened when we tried each tool | [Tool checks](tool-checks/index.md) |
| How the parts fit and communicate | [Architecture](architecture/overview.md), [step-by-step flows](architecture/flows.md) |
| Windows, pages, menus, appearance | [Desktop GUI](interfaces/gui.md) |
| External tools, versions, licences, links | [Tools](tools/index.md) |
| What is done and what is next | [Status](STATUS.md) |
| Every tool's source, documentation, and releases | [Links and releases](tools/links-and-releases.md) |
| The whole system as a clickable map | [System map](architecture/system-map.md) |
| Architecture by the twelve arc42 topics | [arc42](architecture/arc42.md) |
| Quality goals, where parts run, glossary | [Quality](architecture/quality-goals.md), [where it runs](architecture/where-it-runs.md), [glossary](glossary.md) |
| Loading shapes, robots, and environments | [Importing](components/importing.md) |
| Every function of every tool | [Controlling every tool](components/tool-control.md), [meshers](inventories/meshers.md), [renderers](inventories/renderers.md) |
| Names used in the program | [Names](interfaces/naming.md) |
| Every file format | [File formats](architecture/file-formats.md) |
| Slurm and GPUs | [Slurm and GPU support](architecture/slurm-and-gpu.md) |
| Scenes and OpenUSD | [Scenes](components/scene-openusd.md) |
| Room acoustics and robot hearing | [Sound](components/acoustics.md) |
| Human hearing, from sound to nerve signals | [Hearing](components/hearing.md), [ear shapes](references/ear-shapes.md) |
| Robot in a room or street, seeing and reacting | [World view](components/world-view.md) |
| Ready-made rooms, streets, and materials | [Starter library](components/starter-library.md) |
| Realistic images and robot cameras | [Light and rendering](components/light-and-rendering.md) |
| Materials, muscle fatigue, wear | [Materials](components/materials.md) |
| Security and privacy | [Security](architecture/security.md) |
| Command line, Python, configuration | [Interfaces](interfaces/cli-python-config.md) |
| Menus and settings, compared with other programs | [Compared menus](interfaces/compared-menus.md) |
| Solver connections, feature lists, plugins | [Adapters](components/adapters-and-plugins.md) |
| Order of work, trials, risks, status | [Roadmap](roadmap.md) |
| Tests and testing tools | [Test plan](testing/test-plan.md) |
| Systems, versions, containers, releases, licences | [Build and release](build/build-and-release.md) |
| Decisions and their reasons | [Decisions](decisions/index.md) |
| How the design changed | [History](history.md) |
| Other software we studied | [Case studies](case-studies/index.md) |
| Papers, data, standards | [References](references/index.md) |

## Coverage check

| Item | Planned in |
|---|---|
| 1 | Devices, mechanics, adapters. Human-like body and muscles first, others later |
| 2 | Geometry and meshing |
| 3 | Mechanics |
| 4 | Flow, heat, and particles |
| 5 | Sound; light and rendering; scenes; starter library |
| 6 | Devices |
| 7 | Equations and fitting |
| 8 | Jobs and clusters |
| 9 | Mechanics, flow, and sound, each from simple to advanced |
| 10 | Results; light and rendering; sound |
| 11 | GUI; command line, Python, and configuration |
| 12 | Jobs and clusters; Slurm and GPU support |
| 13 | Adapters and plugins; security; build and release |
| 14 | Test plan; build and release |
| 15 | Case studies; references |
| 16 | World view |
| 17 | Hearing. First chain: outer ear to nerve, without shapes. Later: each link in 3D, the path to the brain, and balance |

## Decisions that need the owner

1. Approve the new wording of the [first deliverable](first-deliverable.md), `DES-PLAN-001`.
2. Choose whose [measurements](references/muscle-data.md) judge the muscle model.
3. Answer the five questions in the [user journey](requirements/user-journey.md).
4. Settle the [licence](decisions/0001-open-source-licence.md) before any release.
5. Provide a Linux GPU computer and access to a Slurm cluster for trials T5 and T10.
6. Offer a room that we may photograph, with a camera that saves raw pictures, for trial T13.
7. Answer the seven questions about [hearing](components/hearing.md), and [decision 0027](decisions/0027-solving-hearing.md).

## Folder architecture

Empty folders hold a `.gitkeep` file until they have content.

```text
README.md             front page
CLAUDE.md             context for Claude
docs/
  PLAN.md             this file
  STATUS.md           what is done, and what is next
  roadmap.md          order of work, trials, risks
  history.md          how the design developed
  read-first.md       short introduction, with pictures
  planning-tools.md   how to install and use the planning tools
  index.md, conf.py   contents page and settings for the built manual
  requirements/       what the platform must do
  glossary.md         short meanings of words
  architecture/       how it fits together, flow charts; map/ holds the clickable map
  decisions/          one file per decision, with the reason
  modules/            every module, function, command, record, and error; source/ is the one place to change them
  components/         design of each part we build
  tools/              one page per external tool, with links
  tool-checks/        results and inputs of small runs of each tool
  inventories/        every feature of FEBio, ParaView, the meshers, and Mitsuba
  interfaces/         GUI, CLI, Python, configuration
  case-studies/       ANSYS, Blender, DaVinci Resolve, Unreal, and others
  testing/            test plans
  build/              Linux, WSL2, containers, releases
  references/         papers, datasets, standards
design/gui/           GUI mockup: Qt files, pictures, clickable page
apps/desktop/         desktop application
apps/cli/             command line
core/                 project data, commands, units
engine/               studies, jobs, coupling
adapters/             one folder per external tool
devices/              sensors, actuators, circuits
python/               Python interface
plugins/              example plugins
packaging/            installers and containers; scripts that build tools and fetch anatomy
tests/                one folder per kind of test; planned tests are in docs/testing/cases/
examples/             sample projects
pixi.toml, pixi.lock  exact compiler, libraries, and commands
CMakeLists.txt        build of our C++, with CMakePresets.json
.tools/, .anatomy/    built tools and downloaded shapes, never in Git
build/                made by the build, never in Git
```

## Stages

Plan, GUI mockup, trials, then the build one part at a time with its tests. The
[roadmap](roadmap.md) gives the full order. A stage starts only when the project owner
approves the one before it. The owner asked to begin the foundation before all trials are done.
