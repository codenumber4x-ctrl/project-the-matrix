# Program flow: what happens, where, when, and why

This page follows one study through the whole program. The charts are drawn by GitHub and by
the built manual. A clickable map of the same parts is in `matrix.c4`; see
[planning tools](../planning-tools.md).

## The whole program on one chart

```mermaid
flowchart TB
  subgraph Person["Person"]
    GUI["Desktop window<br/>Qt, ParaView"]
    CLI["Command line<br/>Typer"]
    PY["Python<br/>nanobind"]
  end
  subgraph Core["Core, C++"]
    CMD["Commands<br/>undo, history"]
    PROJ["Project<br/>parts, units, settings"]
    CHECK["Checks<br/>units, missing facts"]
  end
  subgraph Prepare["Prepare"]
    GEO["Geometry<br/>Open CASCADE, Manifold"]
    MESH["Mesh<br/>fTetWild, Netgen, Gmsh"]
    MAT["Materials<br/>values with sources"]
  end
  subgraph Engine["Engine, separate process"]
    PRE["Preflight<br/>time, memory, licences"]
    JOB["Jobs<br/>laptop or Slurm"]
    CPL["Coupling<br/>preCICE"]
  end
  subgraph Solvers["Solvers, each in its own process"]
    FEB["FEBio<br/>tissue, muscle, contact"]
    CHR["Project Chrono<br/>whole body"]
    FEN["FEniCSx, MFEM<br/>heat, own PDEs"]
    FOAM["OpenFOAM<br/>air, dust"]
    ODE["SUNDIALS<br/>circuits, activation, fatigue"]
    SND["PFFDTD, Pyroomacoustics<br/>sound"]
    LGT["Mitsuba 3, Optiland<br/>light"]
  end
  subgraph Out["Results"]
    H5["Results store<br/>HDF5, VTK files"]
    VIEW["View and plot<br/>ParaView"]
    FIT["Compare and fit<br/>PyMC"]
    REP["Report and export"]
  end
  GUI --> CMD
  CLI --> CMD
  PY --> CMD
  CMD --> PROJ --> CHECK
  PROJ --> GEO --> MESH
  MAT --> PROJ
  CHECK --> PRE
  MESH --> PRE
  PRE --> JOB --> CPL
  CPL --> FEB & CHR & FEN & FOAM & ODE
  FEB & CHR & FEN & FOAM & ODE --> H5
  H5 --> SND & LGT
  SND & LGT --> H5
  H5 --> VIEW --> GUI
  H5 --> FIT --> REP
  FIT -. "new values, run again" .-> PROJ
```

## Every step in detail

| No. | What happens | Where | When | Why | Goes in | Comes out |
|---|---|---|---|---|---|---|
| 1 | Window opens and tools are listed | Desktop, tool registry | At start | A missing tool is found before work begins | Installed tools | Start screen |
| 2 | Project is opened and checked | Core | After choosing it | Old or damaged files must not half-open | `project.toml` | Project in memory |
| 3 | File is imported | Geometry worker | On Import | A crash in a file reader must not close the window | STEP, STL, URDF, USD | Parts, units, original kept |
| 4 | Faults are found and repaired | Geometry worker | After import | Solvers need closed shapes | Surfaces | Repaired surfaces, change report |
| 5 | Materials, joints, and devices are set | Core | While editing | Every value needs a unit and a source | Choices | Settings, undo steps |
| 6 | Mesh is made per physics | Mesh worker | On Create mesh, or when out of date | Heat, tissue, and sound need different meshes | Shape, wanted detail | Meshes, quality, fibre directions |
| 7 | Study is checked | Engine | On Check, and always before Run | It is cheaper to stop now than after an hour | Whole project | List of problems |
| 8 | Resources are estimated | Engine | Before Run | The user can choose a laptop, a cluster, or less detail | Mesh size, solver, steps | Time and memory estimate |
| 9 | Input files are written | Adapter | At Run | Each solver has its own language | Project | For example `.feb`, OpenFOAM case |
| 10 | Solver is started | Job manager | At Run, or when Slurm allows | The window stays usable, and may be closed | Input files | Process, job number |
| 11 | Values are exchanged | preCICE | Every coupling step | Heat depends on muscle, and muscle on heat | Force, movement, temperature, heat | The same, on the other mesh |
| 12 | Devices and controller act | Device runtime | Each sample time, for example every 1 ms | Real electronics are slower than physics | Fields at sensors | Voltage, command, activation |
| 13 | Results and restart points are saved | Results writer | At chosen times | Long runs must survive a stop | Solver output | HDF5 or VTK, checksums |
| 14 | Failures are explained | Adapter, engine | When a solver stops | "Diverged" alone helps nobody | Solver log | Place, time, likely cause, next step |
| 15 | Sound and light are solved | Sound and light adapters | After movement is known | They change the movement too little to matter | Movement, shapes, materials | WAV, EXR |
| 16 | Results are shown | Desktop, ParaView | During and after the run | Early sight of a bad run saves time | Results store | 3D view, plots |
| 17 | Data is compared and fitted | Fitting | On request | Shows whether the model matches reality | Measurements, results | Error, new values, ranges |
| 18 | Report or package is written | Report writer | On request | Others must be able to repeat the work | All of the above | HTML or PDF, project package |

## One study over time

```mermaid
sequenceDiagram
  actor P as Person
  participant G as Window
  participant C as Core
  participant E as Engine
  participant F as FEBio
  participant H as Heat solver
  participant D as Devices
  participant R as Results
  P->>G: Run
  G->>C: run_study("Lift 20 N")
  C->>C: check units, materials, mesh
  alt something is missing
    C-->>G: list of problems, nothing started
  else complete
    C->>E: study with fixed settings
    E->>F: write input, start
    E->>H: write input, start
    loop every coupling step
      D->>F: activation at this moment
      F->>H: movement and heat made
      H->>F: temperature
      F->>D: muscle length and force
      Note over F,H: repeat until both agree
      F->>R: save if due
      H->>R: save if due
      R-->>G: progress and newest result
    end
    E->>R: record versions, settings, checksums
    E-->>G: finished
  end
  P->>G: opens Results
```

## The order inside one coupling step

```mermaid
flowchart TD
  A["1 Read sensors at time t"] --> B["2 Controller gives a command, after its delay"]
  B --> C["3 Activation equation: command becomes activation"]
  C --> D["4 Fatigue lowers the force available"]
  D --> E["5 FEBio solves force balance and contact"]
  E --> F["6 Heat made by muscle and friction"]
  F --> G["7 Heat solver finds temperature"]
  G --> H{"8 Do both sides agree?"}
  H -- no, tries left --> E
  H -- no, none left --> I["Go back to t and halve the step"]
  I --> A
  H -- yes --> J["9 Save if due, then move to the next time"]
```

**Why this order:** the command is fixed during the step, as in real sampled electronics.
Force and temperature are repeated together, because each changes the other.

## What each kind of physics gives the others

```mermaid
flowchart LR
  CTRL[Controller] -- command --> ACT[Activation and fatigue]
  ACT -- active stress --> TIS[Tissue and muscle]
  TIS -- joint force --> BODY[Whole body]
  BODY -- bone movement --> TIS
  TIS -- movement, heat made --> HEAT[Heat]
  HEAT -- temperature --> TIS
  HEAT -- temperature --> ACT
  AIR[Air and dust] -- pressure, cooling --> TIS
  AIR -- cooling --> HEAT
  TIS -- moving surface --> AIR
  TIS -- vibration, impacts --> SOUND[Sound]
  BODY -- shapes over time --> LIGHT[Light]
  TIS -- pressure, stretch --> SENS[Sensors]
  SOUND -- pressure at ear --> SENS
  LIGHT -- image --> SENS
  HEAT -- temperature --> SENS
  SENS -- signals --> CTRL
```

A study turns on only the arrows it needs. Each arrow is one way or both ways, and the choice
is written in the study file.

## Where each program runs

```mermaid
flowchart TB
  subgraph Laptop
    W["Window process"] <-- "gRPC, local socket" --> EN["Engine process"]
    EN --> T1["Tool environment: FEBio"]
    EN --> T2["Tool environment: FEniCSx, preCICE"]
    EN --> T3["Tool environment: Project Chrono"]
    EN --> DISK[("Project folder")]
  end
  subgraph Cluster
    SL["Slurm"] --> N1["Node: engine image, Apptainer"]
    N1 --> SCR[("Fast scratch disk")]
  end
  EN -- "SSH: input, job script" --> SL
  SCR -- "results, copied back" --> DISK
```

Tools have separate environments because their libraries clash. The test that showed this is
in [languages and compatibility](../build/language-and-compatibility.md).

## What happens when something goes wrong

| Where | What the person sees | What the program does |
|---|---|---|
| Import | Which part failed, and why | Keeps the project unchanged |
| Mesh | Poor elements marked in 3D | Tries the second mesher if allowed |
| Before run | List of problems, each selects its part | Starts nothing |
| Solver does not converge | Time, place, and largest error | Halves the step, then stops and keeps saved points |
| Solver crashes | Last message and saved point | Window stays open; offers Continue |
| Solvers disagree | Which value and which surface | Repeats, then uses a smaller step |
| Time limit on a cluster | "Will continue" | Saves, submits again, continues |
| Disk full | Space needed and present | Pauses before writing |

## Designs

```{spec} One written flow for every interface
:id: DES-CORE-010
:status: proposed
:links: REQ-START-001, REQ-RUN-005

Window, command line, and Python use the same commands and pass through the same 18 steps.
```
