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
| Each part in detail | [Components](docs/components/) |
| Planned tests | [Tests](docs/testing/cases/index.md) |
| Why things were chosen | [Decisions](docs/decisions/index.md) |
| The mockup, and how to run it | [Mockup guide](design/gui/README.md) |

## Read it as one manual

The plan can be built into one manual, with a menu, a search box, and all tables filled in.
GitHub shows some of those tables empty. On Ubuntu or WSL2, from this folder:

```bash
sudo apt install python3-venv
python3 -m venv .venv-docs
.venv-docs/bin/pip install -r docs/requirements.txt
.venv-docs/bin/sphinx-build -W -b html docs site
```

Then open `site/index.html`. The [full guide](docs/planning-tools.md) covers getting the
files, updating, Windows, and common problems.

## Folders

| Folder | Holds |
|---|---|
| `docs/` | The plan |
| `design/` | The mockup |
| All others | Almost empty until the plan is approved |

## Licence
this code is meant to be mostly open source atleast the first iteration and we are looking at apache 2 but this is still tentative 

It is settled before any release, and there is no licence file until then. See the [decision](docs/decisions/0001-open-source-licence.md).
