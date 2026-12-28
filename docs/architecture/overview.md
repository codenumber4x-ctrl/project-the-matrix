# Architecture

The [system map](system-map.md) shows the same parts as clickable pictures, down to single
functions.

## Main idea

The GUI, command line, and Python all send the same commands to one core. The core holds
the project. The engine runs studies. Adapters connect external tools. No part of the GUI
knows how a particular solver works.

```mermaid
flowchart TD
  GUI[Desktop app] --> C[Command layer]
  CLI[Command line] --> C
  PY[Python] --> C
  C --> P[Project model]
  C --> G[Geometry and meshing]
  C --> S[Study manager]
  S --> F{Preflight}
  F -- fail --> M[Explain and suggest a fix]
  F -- pass --> J[Job manager]
  J --> L[Laptop]
  J --> K[Slurm cluster]
  L --> A[Adapters]
  K --> A
  A --> T[External solvers]
  T --> R[Results store]
  R --> D[Sensors and actuators]
  D --> R
  R --> V[View, render, listen, fit, report]
```

## Parts

| Part | Folder | Language | Depends on | Must not depend on |
|---|---|---|---|---|
| Core | `core/` | C++ with Python access | HDF5, OpenUSD | GUI, any solver |
| Engine | `engine/` | C++ | Core, preCICE | GUI |
| Geometry and meshing | `core/` | C++ | Open CASCADE, Manifold, Netgen, fTetWild | GUI |
| Adapters | `adapters/` | C++, with scripts inside a tool in Python | Engine contract, one tool each | Each other |
| Devices | `devices/` | C++, with the user's rules in Python | Core, SUNDIALS | A particular solver |
| Desktop | `apps/desktop/` | C++ | Core, ParaView, Qt | A particular solver |
| Command line | `apps/cli/` | Python | Core | Desktop |

## Why solvers run as separate programs

- A solver that crashes does not close the application.
- Tools that need different versions of the same library can both be installed.
- GPL tools stay separate from our Apache-2.0 code. This is normally enough, but needs
  legal review before release.
- The same arrangement works on a laptop and a cluster.

The cost is that data must be copied between programs. Where that is too slow, an adapter
may use a library directly inside its own process.

## How parts talk

| Between | Method |
|---|---|
| GUI and engine | gRPC on the same computer, or through SSH to a cluster |
| Python, command line, and core | Direct calls through nanobind |
| Engine and solver | Files and process control |
| Solver and solver | preCICE |
| Results and GUI | HDF5 files, or a ParaView server for large results |

## Designs

```{spec} One project model and one command layer
:id: DES-CORE-001
:status: approved
:links: REQ-START-001, REQ-START-003

Every change is a command with a name, inputs, and an undo. The GUI, command line, and
Python only send commands. The GUI can show any action as a Python line.
```

```{spec} Units are kept with every value
:id: DES-CORE-004
:status: approved
:links: REQ-PHY-004, REQ-IMP-001

Users may enter any unit. The project stores SI. Only adapters convert, into the units
their solver expects. Files without units, such as STL, make the user choose.
```
