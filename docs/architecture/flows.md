# Step-by-step flows

Function names are proposals. Each arrow gets a test before the flow counts as built.

## Opening the platform

```mermaid
sequenceDiagram
  actor U as User
  participant D as Desktop
  participant C as Core
  participant T as Tool registry
  U->>D: starts matrix
  D->>T: list_tools()
  T-->>D: installed, missing, broken
  D->>U: Start screen
  U->>D: opens project
  D->>C: open_project(path)
  C->>C: check version and settings
  C->>T: compare with plugins.lock
  C-->>D: project and list of problems
  D->>U: Build page, problems listed
```

## Importing and meshing

```mermaid
flowchart TD
  A[import_geometry] --> B[keep original, record units]
  B --> C[find_problems]
  C -- faults --> D[repair: automatic or by hand]
  D --> E[measure_change]
  E -- too much change --> D
  E -- accepted --> F[name_regions]
  C -- clean --> F
  F --> G[make_mesh for each physics]
  G --> H{check_quality}
  H -- inverted elements --> G
  H -- poor geometry --> D
  H -- pass --> I[mesh stored in cache]
```

## Pressing Run

```mermaid
sequenceDiagram
  participant D as Desktop, CLI, or Python
  participant C as Core
  participant E as Engine
  participant A as Adapter
  participant S as Solver
  participant R as Results
  D->>C: run_study(name)
  C->>C: validate()
  C->>E: start(study)
  E->>E: preflight()
  E->>A: write_input()
  A->>S: start program
  loop while running
    S-->>A: progress
    A-->>D: progress, residuals, memory
  end
  A->>R: read_results()
  R-->>D: run finished
```

| Step | Where | Uses | Licence |
|---|---|---|---|
| `run_study` | Desktop, CLI, or Python | Qt for the GUI | LGPL |
| `validate` | Core | Our code | Apache-2.0 |
| `preflight` | Engine | Our code | Apache-2.0 |
| `write_input` | Adapter | Our code | Apache-2.0 |
| Start program | Job manager | Laptop, or Slurm | Slurm is GPL, separate |
| Solve | Solver | For example FEBio | MIT |
| `read_results` | Adapter | HDF5 | BSD-3 |
| Show | Desktop | ParaView | BSD-3 |

If `validate` or `preflight` fails, nothing starts, and the GUI selects the item to fix.

## A coupled study with a controller

```mermaid
flowchart LR
  E[Room air, heat, sound] --> B[Body: motion, stress, temperature]
  B --> E
  B --> S[Sensors: physics to voltage]
  E --> S
  S --> C[Controller]
  C --> A[Actuators: command to force]
  A --> B
```

The controller waits for the simulation. One simulated second may take hours, but the
controller sees correct timing.

## Installing a tool

```mermaid
flowchart TD
  A[matrix install febio] --> B[check system, disk, licence]
  B --> C[download fixed version, verify]
  C --> D[own environment]
  D --> E{small known test}
  E -- fail --> F[keep previous version]
  E -- pass --> G[read capabilities]
  G --> H[features appear in GUI, CLI, Python]
```
