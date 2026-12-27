# Planning tools: what to install and how to use them

Commands are for Linux and WSL2 (Ubuntu). Run them from the repository's main folder.

| Tool | What it does | Install needed |
|---|---|---|
| Markdown | Format of every document (`.md`) | No |
| Mermaid | Flow charts written as text inside `.md` files | No, GitHub draws them |
| MADR | One-page format for recording a decision | No |
| GitHub Issues | Task list on the GitHub website | No |
| Sphinx, Furo, Sphinx-Needs | Build one searchable manual and link requirements | Yes, section 1 |
| LikeC4 | Clickable map of the system | Yes, section 2 |
| Qt Widgets Designer | Draws the GUI mockup without code | Yes, section 6 |

To only read the documents, install nothing: open them on GitHub.

## 1. The manual: Sphinx, Furo, and Sphinx-Needs

The manual is every page of the plan in one place, with a menu, a search box, and tables that
GitHub leaves empty. You need Python 3.12 or later, Git, and an internet connection for the
installation.

**Get the files, once.** The repository is private, so sign in to GitHub when asked:

```bash
sudo apt update
sudo apt install git gh python3-venv
gh auth login
gh repo clone codenumber4x-ctrl/project-the-matrix
cd project-the-matrix
```

**Install, once:**

```bash
python3 -m venv .venv-docs
.venv-docs/bin/pip install -r docs/requirements.txt
```

**Build, about a minute:**

```bash
.venv-docs/bin/sphinx-build -W -b html docs site
```

**Open it:**

| System | Command |
|---|---|
| Ubuntu | `xdg-open site/index.html` |
| WSL2 | `explorer.exe site`, then double-click `index.html` |

**Update it later:**

```bash
git pull
.venv-docs/bin/pip install -r docs/requirements.txt
.venv-docs/bin/sphinx-build -W -b html docs site
```

`-W` stops the build on any warning, such as a link to a requirement that does not exist.
`site/` is not saved in Git, because it can always be rebuilt. Flow charts and formulas need an
internet connection to appear. The rest works without one.

| Problem | What to do |
|---|---|
| `ensurepip is not available` | Run `sudo apt install python3-venv`, then try again |
| No matching version found | Check `python3 --version`. It must be 3.12 or later |
| Old pages or menu still show | Add `-E` after `sphinx-build` to rebuild everything |
| A chart shows as text | Connect to the internet and reload |

**Add a page:** create the `.md` file, then add its name to the list in `docs/index.md`.

**Add a requirement:** copy this into a page in `docs/requirements/`:

````text
```{req} Short title
:id: REQ-MESH-009
:status: proposed
:tags: C2

What the platform must do. **Check:** how we know it works.
```
````

- **ID:** `REQ` for a requirement, `DES` for a design, `TST` for a test, then the area
  and three digits. Never reuse an ID.
- **Status:** `proposed`, `approved`, `implemented`, or `verified`. Only the project owner
  approves.
- **Tags:** the coverage item in `PLAN.md`, so `C2` is item 2.
- **Links:** a design or test adds `:links: REQ-MESH-009` to connect to its requirement.

## 2. The system map: LikeC4

Install [Node.js](https://nodejs.org/) version 22.24 or later. Ubuntu's own package is too old, so
follow the steps in the README of the repository. Then:

```bash
npx likec4@1.62.0 start docs/architecture/map
```

This opens the map and redraws it as files change. The map is in
`architecture/map/`, and [system map](architecture/system-map.md) explains how to read and change it.
The views named "Flow" play one step at a time: press **Start**.

To make one file that opens without installing anything:

```bash
npx likec4@1.62.0 build --output-single-file --use-hash-history -o map-site docs/architecture/map
```

## 3. Flow charts: Mermaid

Put this in any `.md` file. Change the words to change the chart.

````text
```mermaid
flowchart LR
  Import --> Mesh --> Solve
```
````

## 4. Decisions: MADR

Create one file per decision in `docs/decisions/`, numbered in order, such as
`0001-short-title.md`:

```text
# Short title
Status: proposed, accepted, rejected, or replaced by 0007
Problem: what we need to decide
Options: what we considered
Choice: what we chose
Reason: why
Cost: what we give up
```

Do not rewrite an accepted decision. Add a new one that replaces it.

## 5. Tasks: GitHub Issues

On the repository's GitHub page, choose **Issues**, then **New issue**. Write one task per
issue and include the requirement ID. Use a **Milestone** for each stage in `PLAN.md`.

## 5b. The code design: build_modules.py

Our own small script, for planning only. It reads `modules/source/*.yaml`, checks that every
function, data type, error, window, and requirement is connected, and writes the [module
pages](modules/index.md), two files of the map, and the list the mockup shows.

```bash
.venv-docs/bin/python docs/modules/build_modules.py
.venv-docs/bin/python docs/modules/build_modules.py --check
```

The second line changes nothing. It fails if a page is out of date.

## 6. The GUI mockup: Qt Widgets Designer

To only look at it, open `design/gui/index.html` in a browser. To run or change it, follow the
guide in `design/gui/README.md`, which lists every program to install.

## Official documentation

- [Qt Widgets Designer](https://doc.qt.io/qt-6/qtdesigner-manual.html)
- [Markdown on GitHub](https://docs.github.com/en/get-started/writing-on-github)
- [Mermaid](https://mermaid.js.org/)
- [Sphinx](https://www.sphinx-doc.org/)
- [Furo](https://pradyunsg.me/furo/)
- [MyST, Markdown for Sphinx](https://myst-parser.readthedocs.io/)
- [Sphinx-Needs](https://sphinx-needs.readthedocs.io/)
- [LikeC4](https://likec4.dev/)
- [MADR](https://adr.github.io/madr/)
