# Adapters, capability catalogue, and plugins

![Tool manager window of the mockup](../../design/gui/screens/window-tools-dark.webp)

*Tool manager window in the mockup, with sample data.*

## The adapter contract

Every tool is connected through the same functions, whether it is a mesher, solver, renderer,
viewer, or analysis tool:

| Function | Job |
|---|---|
| `describe()` | List all features, parameters, units, and limits |
| `call(function, arguments)` | Run any one function of the tool |
| `get_option()`, `set_option()` | Read or change any setting |
| `check(study)` | Find problems before running |
| `write_input(study)` | Create the solver's own files |
| `start()`, `stop()` | Control the program |
| `progress()` | Report time, convergence, memory, and errors |
| `read_results()` | Convert results to our format and units |
| `advance(dt)`, `get()`, `set()` | Step and exchange values, for coupling |
| `save()`, `restore()` | Continue later, or repeat a step |

An adapter without the last two groups can still run alone, but not in coupled studies.

## Capability catalogue

```mermaid
flowchart LR
  A[Solver] --> B[describe]
  B --> C[Catalogue]
  C --> D[GUI forms]
  C --> E[Command line and Python]
  C --> F[Checks]
  C --> G[Reference pages]
```

FEBio's source shows this is possible: its registered features can be listed by a program,
and each one's parameters can be read after creating it. Units and default values still
need checking in trial T2. For tools without such a list, such as OpenFOAM, we read their
documentation or source files.

| Label | Meaning |
|---|---|
| Available | The platform can use it |
| Tested | It passes our tests |
| Validated | It matches a stated experiment or exact solution |

**Three ways to use a feature:** guided, with common choices; full, with every option; and
raw, editing the solver's own file. How this works for every tool, in the window, command line,
and Python, is in [controlling every tool](tool-control.md).

## Plugins

A plugin can add a solver, material, device, importer, panel, or report. It has a small
file stating its name, version, licence, and what it adds. Python plugins run in a separate
process. A private plugin is installed from a local file and is never sent anywhere.

## Designs

```{spec} One contract for every tool
:id: DES-ADP-001
:status: approved
:links: REQ-PHY-001, REQ-RUN-001

All adapters pass the same set of tests, so one solver can replace another.
```

```{spec} Capability catalogue
:id: DES-ADP-002
:status: approved
:links: REQ-PHY-002

Built when a tool is installed, and rebuilt when it changes. A test compares it with the
tool's own list.
```

```{spec} Plugins, including private ones
:id: DES-ADP-003
:status: approved
:links: REQ-OUT-002, REQ-START-002

Private items are marked. Export leaves them out unless the user includes them, and lists
what was left out. The platform works fully without internet.
```
