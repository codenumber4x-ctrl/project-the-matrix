# Studies, jobs, clusters, and GPUs

## From study to job

```mermaid
flowchart LR
  A[Study steps] --> B[Order by dependency]
  B --> C[Preflight]
  C --> D{Where?}
  D --> E[Laptop queue]
  D --> F[Slurm over SSH]
  E --> G[Watch, save progress]
  F --> G
  G --> H[Collect results]
```

| Situation | How it runs |
|---|---|
| One solver | One job |
| Steps in sequence | Jobs that wait for each other |
| Many variations, such as fitting | Slurm job array |
| Coupled solvers | One job, one part per solver |
| Coupled solvers needing different hardware | Slurm heterogeneous job |

Jobs are sent with Slurm's normal commands over SSH. Slurm also has a web service, but not
every cluster turns it on.

## Preflight checks

| Check | Result if it fails |
|---|---|
| Missing material, condition, or unit | Stop |
| Inverted elements | Stop |
| Tool missing or wrong version | Stop, offer to install |
| Not enough disk | Stop |
| Estimated memory too large | Stop if clearly too large, warn if close |
| GPU missing or too small | Use the CPU if possible, and say so |
| Time limit likely too short | Warn |
| Poor but usable mesh | Warn, show where |

Memory estimates start from published guidance and are corrected with measurements from
finished runs on the same computer.

## What each solver can use

| Solver | Cores | Several computers | GPU |
|---|---|---|---|
| FEBio | Yes | No sign of support | None found |
| Kratos | Yes | Yes, but not for contact | Experimental, coupling only |
| MOOSE | Yes | Yes; contact to be tested | In progress |
| Chrono | Yes | To be tested | Some modules |
| FEniCSx | Yes | Yes | Linear solves, through PETSc |
| OpenFOAM | Yes | Yes | Add-ons |
| PFFDTD | Yes | No sign of support | NVIDIA |
| Mitsuba 3 | Yes | One job per image | NVIDIA |

## Designs

```{spec} Studies are steps that can stand alone
:id: DES-RUN-001
:status: approved
:links: REQ-RUN-001

A study is a list of steps. Each step can run alone, use saved results from an earlier
step, or be joined with others in a coupled group.
```

```{spec} Preflight before every run
:id: DES-RUN-002
:status: approved
:links: REQ-RUN-002

Run all checks above and show memory, disk, and hardware before starting.
```

```{spec} One job manager for laptop and cluster
:id: DES-RUN-003
:status: approved
:links: REQ-RUN-003

The project does not change between computers. Cluster details, such as partitions and
accounts, live in a separate settings file for that cluster.
```

```{spec} Runs can continue
:id: DES-RUN-004
:status: approved
:links: REQ-RUN-004

Use the solver's own restart files where they exist. Otherwise continue from the last
finished step. A coupled group saves all its solvers at the same simulated time.
```

```{spec} Failures are translated
:id: DES-RUN-005
:status: approved
:links: REQ-RUN-005

Each adapter lists its solver's known errors with a plain explanation and what to try. The
original log stays available. A retry never changes physics settings without asking.
```

```{spec} Coupling in three strengths
:id: DES-RUN-006
:status: approved
:links: REQ-RUN-001

One-way: results pass once. Two-way: solvers exchange at each step. Repeated: solvers
repeat a step until they agree. Each solver keeps its own time step. Every exchange checks
that force, heat, and mass are conserved.
```
