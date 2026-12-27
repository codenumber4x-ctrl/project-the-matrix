# Planning tools: what to install and how to use them

Commands are for Linux and WSL2 (Ubuntu). Run them from the repository's main folder.

| Tool | What it does | Install needed |
|---|---|---|
| Markdown | Format of every document (`.md`) | No |
| Mermaid | Flow charts written as text inside `.md` files | No, GitHub draws them |
| MADR | One-page format for recording a decision | No |
| GitHub Issues | Task list on the GitHub website | No |
| Sphinx, Sphinx-Needs | Build one searchable manual and link requirements | Yes, section 1 |
| LikeC4 | Clickable map of the system | Yes, section 2 |
| Qt Widgets Designer | Draws the GUI mockup without code | Yes, section 6 |

To only read the documents, install nothing: open them on GitHub.

## 1. The manual: Sphinx and Sphinx-Needs

Install once:

```bash
sudo apt install python3-venv
python3 -m venv .venv-docs
.venv-docs/bin/pip install -r docs/requirements.txt
```

Build the manual, and repeat after any change:

```bash
.venv-docs/bin/sphinx-build -W -b html docs site
```

Open `site/index.html`. On WSL2, `explorer.exe site` opens the folder in Windows.
`-W` stops the build on any warning, such as a link to a requirement that does not exist.
`site/` is not saved in Git, because it can always be rebuilt.
Flow charts in the built manual need an internet connection to appear.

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

Install [Node.js](https://nodejs.org/) version 22 or later. Then:

```bash
npx likec4@1.62.0 start docs/architecture
```

This opens the map and redraws it as files change. The map is `architecture/matrix.c4`.
The views named "Flow" play one step at a time: press **Start**.

To make one file that opens without installing anything:

```bash
npx likec4@1.62.0 build --output-single-file -o map docs/architecture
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
Status: proposed, accepted, or replaced by 0007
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

## 6. The GUI mockup: Qt Widgets Designer

To only look at it, open `design/gui/index.html` in a browser. To change it, install once:

```bash
python3 -m venv .venv-gui
.venv-gui/bin/pip install PySide6==6.12.1 pillow
sudo apt install libegl1
```

Then open a window, and rebuild the page after saving:

```bash
.venv-gui/bin/pyside6-designer design/gui/main_window.ui
QT_QPA_PLATFORM=offscreen .venv-gui/bin/python design/gui/build_mockup.py
```

## Official documentation

- [Qt Widgets Designer](https://doc.qt.io/qt-6/qtdesigner-manual.html)
- [Markdown on GitHub](https://docs.github.com/en/get-started/writing-on-github)
- [Mermaid](https://mermaid.js.org/)
- [Sphinx](https://www.sphinx-doc.org/)
- [MyST, Markdown for Sphinx](https://myst-parser.readthedocs.io/)
- [Sphinx-Needs](https://sphinx-needs.readthedocs.io/)
- [LikeC4](https://likec4.dev/)
- [MADR](https://adr.github.io/madr/)
