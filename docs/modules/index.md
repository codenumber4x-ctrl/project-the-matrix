<!-- Written by build_modules.py from source/. Change the source, not this page. -->

# Modules, from top to bottom

The whole program as it will be coded: every module, its files, its functions with inputs and
outputs, what each one calls, and what can go wrong. Names are proposals until the code exists.

| Program or library | Runs | Folder | Modules | Functions |
|---|---|---|---|---|
| [Desktop application](desktop.md) | matrix | `apps/desktop/` | 13 | 67 |
| [Command line](cli.md) | matrix COMMAND | `apps/cli/` | 4 | 22 |
| [Python interface](python.md) | inside python, the command line, Jupyter, and jobs | `python/matrix/` | 7 | 41 |
| [Core](core.md) | inside the window, Python, geometry worker, and engine | `core/` | 14 | 71 |
| [Geometry and mesh worker](geometry.md) | matrix-geometry | `core/geometry/` | 11 | 55 |
| [Engine](engine.md) | matrix-engine | `engine/` | 11 | 56 |
| [Adapters](adapters.md) | inside the engine, geometry worker, window, and Python | `adapters/` | 23 | 78 |
| [Device runtime](devices.md) | matrix-devices | `devices/` | 6 | 24 |
| [Results](results.md) | inside the engine, window, and Python | `core/results/` | 4 | 21 |
| [Compare, fit, and report](analysis.md) | matrix-analysis | `engine/analysis/` | 4 | 15 |
| [Tools, plugins, and starter library](manager.md) | inside the window, command line, Python, and engine | `core/manager/` | 4 | 20 |
<<<<<<< HEAD
| **Total** | | | **101** | **467** |

| Also | Holds |
|---|---|
| [Commands](commands.md) | 109 actions, each from the window, command line, and Python |
| [Data records](data.md) | 93 records with every field, and where they are kept |
=======
| **Total** | | | **101** | **462** |

| Also | Holds |
|---|---|
| [Commands](commands.md) | 105 actions, each from the window, command line, and Python |
| [Data records](data.md) | 95 records with every field, and where they are kept |
>>>>>>> worktree-agent-a83e9f49d83d098fb
| [Errors](errors.md) | 35 codes, who raises them, and what to do |
| [Windows](windows.md) | 149 mockup windows, and the functions behind each |

The [system map](../architecture/system-map.md) draws the same functions and their calls.

## Who calls whom

An arrow means that at least one function calls another.

```mermaid
flowchart TD
  desktop["Desktop application"]
  cli["Command line"]
  python["Python interface"]
  core["Core"]
  geometry["Geometry and mesh worker"]
  engine["Engine"]
  adapters["Adapters"]
  devices["Device runtime"]
  results["Results"]
  analysis["Compare, fit, and report"]
  manager["Tools, plugins, and starter library"]
  adapters --> analysis
  adapters --> core
  adapters --> devices
  adapters --> engine
  adapters --> geometry
  adapters --> results
  analysis --> adapters
  analysis --> core
  analysis --> engine
  analysis --> results
  cli --> core
  cli --> manager
  cli --> python
  core --> geometry
  desktop --> adapters
  desktop --> core
  desktop --> engine
  desktop --> geometry
  desktop --> manager
  desktop --> python
  desktop --> results
  devices --> adapters
  devices --> core
  devices --> manager
  devices --> results
  engine --> adapters
  engine --> core
  engine --> devices
  engine --> geometry
  engine --> manager
  engine --> results
  geometry --> adapters
  geometry --> core
  geometry --> results
  manager --> adapters
  manager --> core
  manager --> engine
  manager --> geometry
  python --> adapters
  python --> analysis
  python --> core
  python --> devices
  python --> engine
  python --> geometry
  python --> manager
  python --> results
  results --> core
  results --> manager
```

## Change it

Edit the files in `docs/modules/source/`, then run:

```bash
.venv-docs/bin/python docs/modules/build_modules.py
```

It stops if a function calls something that does not exist, a data type is not described, a
window or requirement has no function, or an error is never raised. Then it writes these pages
and `docs/architecture/map/platform.c4`.

```{toctree}
:maxdepth: 1
:hidden:

desktop
cli
python
core
geometry
engine
adapters
devices
results
analysis
manager
commands
data
errors
windows
```
