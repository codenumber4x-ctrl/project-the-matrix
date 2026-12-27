# Project The Matrix

An open-source desktop platform for simulating any robot in any environment: shapes, meshing,
flexible bodies, air, heat, sound, light, sensors, and muscles. It will run on a laptop or a
cluster, with a window, a command line, and Python.

**Current stage: planning.** There is no product code yet. This repository holds the plan and
a mockup of the program.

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

## Three ways to look at the plan

| What | Shows | Needs |
|---|---|---|
| [System map](#1-the-system-map-likec4) | The whole system as clickable pictures: programs, parts, functions, outside tools, and flows | Node.js |
| [Manual](#2-the-manual-sphinx) | Every page of the plan, with a menu and search | Python |
| [Mockup](#3-the-mockup-of-the-program) | Every window of the planned program, clickable | Nothing |

They open in a browser because that is the easiest way to read a plan. The platform itself will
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
2. Click the magnifier on a box to go inside it: programs, then parts, then functions.
3. Click the arrow at the top left to go back. **Ctrl+K** searches for any part or tool.
4. Click a box to read what it does, and what it is joined to.
5. Open a view named **Flow**, press **Start**, and step through it.

**Make one file** that opens without LikeC4, to keep or send:

```bash
npx likec4@1.62.0 build --output-single-file --use-hash-history -o map-site docs/architecture/map
```

Open it with `xdg-open map-site/index.html`, or on WSL2 with `explorer.exe map-site`.

**Change the map:** edit a `.c4` file in `docs/architecture/map/`, then check it:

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

## Folders

| Folder | Holds |
|---|---|
| `docs/` | The plan |
| `design/` | The mockup |
| All others | Almost empty until the plan is approved |

## Licence
this code is meant to be mostly open source atleast the first iteration and we are looking at apache 2 but this is still tentative 

It is settled before any release, and there is no licence file until then. See the [decision](docs/decisions/0001-open-source-licence.md).
