# GUI mockup

Every window of the planned program, drawn with Qt and filled with sample data. Nothing is
simulated. The written design is in [`docs/interfaces/gui.md`](../../docs/interfaces/gui.md).

| Shown | Count |
|---|---|
| Pages, each in normal, empty, busy, error, and missing-tool states | 8 pages, 61 views |
| Windows: files, repair, solvers, tool functions, settings files, clusters, errors, results, settings, help | 121 |
| Screen sizes besides 1440 by 900 | 3 |
| Themes | Dark and light |

## Look at it

Nothing to install. Download the repository and open `design/gui/index.html` in a browser.

1. Choose a window from the list at the top left, or click the buttons in the picture.
2. Choose a state of the page from the row below it.
3. Point at any part to read what it does, which tool does the work, and its requirement.

## Run the real windows

Tested on Ubuntu 24.04 with Python 3.13 and 3.12. On Windows, use WSL2 with Ubuntu 24.04.

Install the system libraries that Qt needs, and the font:

```bash
sudo apt update
sudo apt install python3-venv libegl1 libgl1 libdbus-1-3 libfontconfig1 libxkbcommon0 \
  libxkbcommon-x11-0 libxcb-cursor0 libxcb-icccm4 libxcb-image0 libxcb-keysyms1 \
  libxcb-render-util0 libxcb-xkb1 libxcb-shape0 fonts-inter
```

Install the two Python packages in their own folder, from the main folder of the repository:

```bash
python3 -m venv .venv-gui
.venv-gui/bin/pip install PySide6==6.12.1 pillow==13.0.0
```

Open the windows:

```bash
.venv-gui/bin/python design/gui/build_mockup.py --show
.venv-gui/bin/python design/gui/build_mockup.py --show --light
```

Buttons and menus open the same windows as on the page. The extra menu **Mockup states**
shows a page empty, busy, with an error, or with a missing tool.

## Change it and build it again

```bash
.venv-gui/bin/pyside6-designer design/gui/windows/import.ui
.venv-gui/bin/python design/gui/build_mockup.py
```

The second command needs no screen. It takes about 25 seconds, and writes `screens/` and
`index.html` again.

## Files

| File | Holds |
|---|---|
| `main_window.ui` | Menus, outline, pages, and lower panel |
| `pages/` | Each page in each state |
| `panels/` | Contents of the outline and lower panel for each state |
| `windows/` | One file per window |
| `images/` | 3D pictures and plots, each marked as real or sample |
| `mockup.json` | List of pages, states, windows, and sizes |
| `functions.json` | The functions behind each window and button. Written by `docs/modules/build_modules.py` |
| `build_mockup.py` | Shows the windows, or makes the pictures and page |
| `page_template.html` | Page without its contents |
| `index.html`, `screens/` | Made by the build. Do not edit |

## If something fails

| Message | Cause | Fix |
|---|---|---|
| `libEGL.so.1: cannot open shared object file` | System library missing | Run the `apt install` line |
| `Could not load the Qt platform plugin "xcb"` | Screen libraries missing, or no screen | Run the `apt install` line. Without a screen, leave out `--show` |
| Letters look different or text is cut off | Font missing | Install `fonts-inter` |

## Where the content comes from

- Solver settings, defaults, and messages follow the installed tools and our
  [tool checks](../../docs/tool-checks/index.md). Values, times, and results are samples.
- Pictures with a green label come from real tools: the
  [small 3D runs](../../docs/tool-checks/small-3d-runs.md), a small TouchSim run, and light
  rendering by Mitsuba 3. Values beside them match where the run gave one.
- Pictures marked "Sample" are drawn. This includes every "Measured" point in the plots.
- The arm is made from simple shapes. It contains nothing from Z-Anatomy.
