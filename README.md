# Project The Matrix

An open-source desktop platform for simulating any robot in any environment: shapes, meshing,
flexible bodies, air, heat, sound, light, sensors, and muscles. It will run on a laptop or a
cluster, with a window, a command line, and Python.

**Current stage: the foundation has begun.** The plan was approved on 27 December 2026. A bone or
muscle now goes from its file to a mesh, a study, a run, and a result, in a first
[window](#the-window), on the command line, and in Python. No part is finished. To try
it, see [build and test](#build-and-test).

![Mockup of the World page: a sample arm in an office, with its eye view and muscle stress](design/gui/screens/world-normal-dark.webp)

*Mockup with sample data.*

## Start here

| To see | Open |
|---|---|
| The idea in five minutes, with pictures | [Read this first](docs/read-first.md) |
| The whole plan | [Master plan](docs/PLAN.md) |
| What is done and what is next | [Status](docs/STATUS.md) |
| What will be built first | [First deliverable](docs/first-deliverable.md) |
| Order of work and risks | [Roadmap](docs/roadmap.md) |
| What the platform must do | [User journey and requirements](docs/requirements/user-journey.md) |
| How the parts fit together | [Architecture](docs/architecture/overview.md) |
| The whole system as clickable pictures | [System map](docs/architecture/system-map.md) |
| The architecture by the arc42 topics | [arc42](docs/architecture/arc42.md) |
| How shapes, robots, and environments are loaded | [Importing](docs/components/importing.md) |
| How every function of every tool is reached | [Controlling every tool](docs/components/tool-control.md) |
| Each part in detail | [Components](docs/components/) |
| Planned tests | [Tests](docs/testing/cases/index.md) |
| Why things were chosen | [Decisions](docs/decisions/index.md) |
| The mockup, and how to run it | [Mockup guide](design/gui/README.md) |

## Build and test

On Linux, with Git and [Pixi](https://pixi.prefix.dev/) 0.87.0 or newer. An older Pixi is refused. To
get the version we use:

```bash
curl -fsSL https://pixi.sh/install.sh | PIXI_VERSION=v0.87.0 bash
```

Then open a new terminal, and in this folder:

```bash
pixi install                                      # compiler, libraries, Python
pixi run -e tools ftetwild                        # builds the mesher, once
pixi run -e tools febio                           # builds the solver, once, takes long
bash packaging/anatomy/fetch_bodyparts3d.sh       # real bones and muscles for the tests, 137 MB
bash packaging/anatomy/fetch_body_cases.sh        # optional: stored cases of the whole body, private, 540 MB
pixi run test
pixi run matrix run examples/femur-stance.yaml    # a first study, about a minute
```

For water through a plain channel, get OpenFOAM (GPL, about 1 GB, optional), then run the example in a new project:

```bash
pixi run -e openfoam openfoam
pixi run matrix new water.matrix && cd water.matrix
pixi run matrix study new channel --kind channel && pixi run matrix run channel
```

For a picture with true light, get [Mitsuba 3](docs/tools/mitsuba.md) with `pixi run -e render mitsuba` (BSD, about
700 MB, optional). Then, in a project with a part, `pixi run matrix camera new front && pixi run matrix render`
writes `picture.png` into `runs/picture-1/`, with its settings and versions beside it.

For a copy of the files, see the [commands below](#four-ways-to-look-at-the-plan). After a `git pull`, run
`pixi run build` again, and the two builds of tools only if a script in `packaging/` has changed.

What the `matrix` command and Python do so far is in the [examples](examples/README.md). `pixi run matrix --help`
lists all commands. They use the project of the folder you stand in. To have them in every folder:

```bash
alias matrix='pixi run --manifest-path ~/project-the-matrix/pixi.toml matrix'
```

One test needs `strace`, and the tests of the window need Xvfb: `sudo apt install strace xvfb`. The tests of
result files and pictures use the ParaView of the window: `pixi install -e window`. To draw, ParaView needs
a library that a new Ubuntu or WSL2 may lack: `sudo apt install libegl-mesa0`.

This is for developers. Users will later install a ready program and add FEBio with
`matrix install febio`, without building anything. That is planned and does not exist yet. More is in
[build and release](docs/build/build-and-release.md).

### The window

It needs a Linux desktop. Its libraries, with Qt and ParaView, take 4 GB:

```bash
pixi run -e window build-window
pixi run -e window window                         # or with the folder of a project at the end
pixi run -e window test-window                    # its tests, without a screen
```

It imports, repairs, meshes, checks, runs, and shows results, with undo for each step. What belongs to
a later version is grey, or says so. It was tried without a graphics card only, and not yet on WSL2.

## Four ways to look at the plan

| What | Shows | Needs |
|---|---|---|
| [System map](#1-the-system-map-likec4) | The whole system as clickable pictures: programs, modules, functions and their calls, outside tools, and flows | Node.js |
| [Manual](#2-the-manual-sphinx) | Every page of the plan, with a menu and search | Python |
| [Mockup](#3-the-mockup-of-the-program) | Every window of the planned program, clickable, with the functions behind each button | Nothing |
| [Code design](#4-the-code-design) | Every module, function, command, record, and error | Nothing to read, Python to change |

The first three open in a browser because that is the easiest way to read a plan. The platform itself will
be a desktop program.

**First, get the files, once.** Commands are for Ubuntu, or Ubuntu inside Windows (WSL2). The
repository is private, so sign in to GitHub when asked:

```bash
sudo apt update
sudo apt install git gh curl python3-venv
gh auth login
gh repo clone codenumber4x-ctrl/project-the-matrix
cd project-the-matrix
```

Run all commands below from this folder. To get later changes, run `git pull`.

### 1. The system map (LikeC4)

**Install Node.js, once.** The map needs version 22.24 or later. Ubuntu's own package is too old,
so use [nvm](https://github.com/nvm-sh/nvm), which installs it for your user only:

```bash
curl -o- https://raw.githubusercontent.com/nvm-sh/nvm/v0.42.0/install.sh | bash
source ~/.nvm/nvm.sh
nvm install 22
node --version
```

The last command must show `v22.24.0` or higher.

**Open the map:**

```bash
npx likec4@1.62.0 start docs/architecture/map
```

The first time, answer `y` to download LikeC4. Then open the address it prints, normally
<http://localhost:5173>. The map redraws itself when a file changes. Press **Ctrl+C** in the
terminal to stop.

**Find your way:**

1. Open **1. The Matrix and its surroundings**.
2. Click the magnifier on a box to go inside it: programs, then modules, then functions.
3. Click the arrow at the top left to go back. **Ctrl+K** searches for any part or tool.
4. Click a box to read what it does, and what it is joined to.
5. Open a view named **Flow**, press **Start**, and step through it.

**Make one file** that opens without LikeC4, to keep or send:

```bash
npx likec4@1.62.0 build --output-single-file --use-hash-history -o map-site docs/architecture/map
```

Open it with `xdg-open map-site/index.html`, or on WSL2 with `explorer.exe map-site`.

**Change the map:** our own modules and functions come from the [code design](#4-the-code-design).
Change them there. For tools, flows, and pictures, edit the other `.c4` files in
`docs/architecture/map/`. Then check:

```bash
npx likec4@1.62.0 validate docs/architecture/map
```

| Problem | What to do |
|---|---|
| `npx: command not found` | Run `source ~/.nvm/nvm.sh`, or open a new terminal |
| `Unsupported engine`, or a syntax error at start | `node --version` is below 22.24. Run `nvm install 22` |
| Port already in use | Stop the other copy with Ctrl+C, or use the address it prints |
| A view is missing or empty | Run the check above. It names the file and line |

What each file and colour means is in [system map](docs/architecture/system-map.md).

### 2. The manual (Sphinx)

GitHub shows some tables of the plan empty. The manual fills them in.

```bash
python3 -m venv .venv-docs
.venv-docs/bin/pip install -r docs/requirements.txt
.venv-docs/bin/sphinx-build -W -b html docs site
```

Then open it with `xdg-open site/index.html`, or on WSL2 with `explorer.exe site`. After a
`git pull`, run the last two commands again. The [full guide](docs/planning-tools.md) covers
adding pages and common problems.

### 3. The mockup of the program

Open `design/gui/index.html` in a browser, or run `xdg-open design/gui/index.html`. Nothing to
install. To run the same windows as real desktop windows, follow the [mockup
guide](design/gui/README.md).

Point at any button or window. Below the picture you see what it does, the same action in the
command line and Python, and the functions that run. Click a function for its inputs, outputs,
calls, errors, and file.

### 4. The code design

Read it on GitHub: [modules](docs/modules/index.md), [commands](docs/modules/commands.md), [data
records](docs/modules/data.md), [errors](docs/modules/errors.md), and [windows](docs/modules/windows.md).

The manual, map, and mockup all take this from one place, `docs/modules/source/`, so they cannot
disagree. **To change a module or function:**

```bash
python3 -m venv .venv-docs
.venv-docs/bin/pip install -r docs/requirements.txt
nano docs/modules/source/05-geometry.yaml
.venv-docs/bin/python docs/modules/build_modules.py
```

Skip the first two lines if you have built the manual before. A function is one line: `name(inputs)
-> output | what it does | what it calls | errors`. The last command writes the pages and the map.
It stops and names the problem if something is not connected. To bring the change into the
mockup's pictures page, follow "Change it" in the [mockup guide](design/gui/README.md).

## Folders

| Folder | Holds |
|---|---|
| `docs/` | The plan |
| `design/` | The mockup |
| `core/` | C++: units, files, projects and their commands, shapes, meshes, results |
| `engine/` | C++: the program that runs studies, and the starting of tools |
| `adapters/` | C++: connects fTetWild, FEBio, Open CASCADE, and ParaView |
| `devices/` | Python: activation and fatigue of a muscle over time |
| `packaging/` | Scripts that build the tools and fetch the shapes |
| `tests/` | Tests, one folder per kind |
| `apps/`, `python/` | The window, the `matrix` command, and `import matrix` in Python |
| `examples/` | Two studies, and how to run them |
| `plugins/` | Empty so far |
| `.tools/`, `.anatomy/`, `build/` | Made on your computer, never in Git |

## Licence
this code is meant to be mostly open source atleast the first iteration and we are looking at apache 2 but this is still tentative 

It is settled before any release, and there is no licence file until then. See the [decision](docs/decisions/0001-open-source-licence.md).
