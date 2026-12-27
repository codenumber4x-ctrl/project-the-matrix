# Desktop GUI design

This is the written design. The mockup in `design/gui/` follows it, and both need approval
before GUI code starts.

![Build page of the mockup](../../design/gui/screens/build-normal-dark.webp)

*Build page in the mockup, with sample data.*

## Ideas taken from other tools

| Idea | From | Why |
|---|---|---|
| Pages that follow the work | DaVinci Resolve | Each page shows only its own tools |
| Status icon on every item in the tree | ANSYS | Users see what is missing |
| Tree, large 3D view, and properties | Blender, Unreal | A known layout |
| Command search and extensions | VS Code | Fast for experts, open to plugins |
| Filters as a chain | ParaView | Results stay editable |

## Start screen

New project, open project, recent projects, examples, and tool status. If tools are
missing, it says which and offers to install them. It works without internet.

## Main window

```text
+----------------------------------------------------------------------------+
| File  Edit  View  Tools  Help            [Search commands]   Laptop v  Jobs |
| BUILD   MESH   PHYSICS   DEVICES   STUDY   RESULTS   WORLD   RENDER        |
+----------------+-------------------------------------------+---------------+
| OUTLINE        |                                           | DETAILS       |
| arm         ok |                                           | Biceps        |
|  bones      ok |                                           | Material      |
|  muscles    !  |                 3D VIEW                   | Active tissue |
|   biceps    ?  |                                           | Activation    |
| room        ok |                                           | 0.6           |
| studies        |                                           | Detail level  |
+----------------+-------------------------------------------+---------------+
| Problems (2) | Jobs | Plots | Timeline | Sound | Python | Log             |
+----------------------------------------------------------------------------+
```

The operating system draws the title bar with minimise, maximise, and close, as for any
desktop program. The mockup's pictures start below it, so they do not show it.

Status icons: complete, warning, missing information, out of date, running, failed. Each
has its own shape, not only a colour.

## Pages

| Page | Main actions | Uses |
|---|---|---|
| Build | Import, arrange parts, joints, materials, environment | Open CASCADE, Manifold, OpenUSD |
| Mesh | Repair geometry, generate meshes, layers, quality view, fibre directions | fTetWild, Netgen, optional Gmsh |
| Physics | Physics per region, conditions, detail level, custom equations | Capability catalogue |
| Devices | Place sensors and actuators, circuit editor, nerve input and output, computation | Our device library, SUNDIALS, TouchSim |
| Study | Steps, coupling, solver settings, resources, run | Engine, all solvers |
| Results | Filters, plots, signals, comparison, fitting, reports | ParaView, PyMC |
| World | Step the robot through a room or street, watch its eyes, ears, and body, change and continue | Our engine, ParaView, Mitsuba 3 |
| Render | Cameras, lights, materials, image and film settings, sound playback | Mitsuba 3, Optiland |

Users may move between pages freely. Pages are not forced steps.

## Menus

| Menu | Contents |
|---|---|
| File | New, open, recent; save, save a copy, revert to saved; project files, project settings; import, import environment, take from another project, refresh from file, find missing files; work on one file, export, save picture, package project; settings, quit |
| Edit | Undo, redo, repeat or adjust last action, history; cut, copy, paste, duplicate, rename, delete, suppress; select all, invert, grow, select by rule, find; move and rotate, local axes, parameters, comments and labels |
| View | Panels, layouts, saved views, new window; fit all, zoom to selection, previous view; show all, hide others, see-through, wireframe, show mesh, exploded view, sections; units shown, theme, full screen |
| Tools | Tool manager, tool functions, plugins, jobs and clusters, notifications; solver settings, settings files, material library, equation and circuit editors, nerves, fitting; macros, Python console, unit converter |
| Help | Guides, examples, reference, command line, quick keys, what's new, licences, system check, report a problem, about |

Repeat last action, exploded view, unit converter, and what's new come in a later version. How this
list was checked: [compared menus](compared-menus.md).

A bar above the 3D view holds what a click selects, how parts are drawn, and where to look.

## Saving

By default every change is saved at once, with full history. A user can choose to save only with
**File > Save** or Ctrl+S. Automatic copies for recovery are kept in both cases. Revert goes back to
the last save, and History goes back to any change.

Labels follow [established names](naming.md).

## Editors

- **Material:** curves, values with units, sources, and a one-element test plot
- **Equation:** the equation, its symbols and units, and live checks
- **Circuit:** parts and wires, with voltage plots
- **Study:** steps as a list or as a connected diagram
- **Raw file:** the solver's own input, marked when it differs from the forms

## Behaviour

- Long tasks run in the background, with progress and Cancel.
- Everything that changes the project can be undone. Finished runs cannot be edited.
- Each page has guided and full settings, with a link to the raw file.
- An error states what happened, where, and what to do, and selects the item.
- The 3D view shows the current unit, time, and scale at all times.

## Appearance

| Choice | Reason |
|---|---|
| Neutral dark theme by default, light theme included | Colours in results and images look correct against grey |
| One accent colour | Marks the selection and main action only |
| Red, amber, and green for status only | Their meaning stays clear |
| Even colour maps, not rainbow | Rainbow maps create false edges |
| Simple sans-serif text, fixed-width numbers | Values line up |
| Compact and comfortable spacing | Large screens and laptops |

## Use by everyone

- Every action works from the keyboard, and the current position is always visible.
- Text and controls scale up to 200%.
- Text has a contrast of at least 4.5 to 1, the level set by the WCAG guidelines.
- Status has a shape and a word as well as a colour. Colour maps suit colour-blind users.
- Controls have names that screen readers can read, through Qt's accessibility support. The
  3D view offers its key values as a table.
- Movement in the interface can be turned off.
- All text is kept in translation files, with English first.

## The mockup

The windows are drawn in **Qt Widgets Designer**, with no code. Its `.ui` files can be loaded by
the finished program, so the work is kept.

Its folder has a guide, `design/gui/README.md`, to look at it, run it, and build it, with every
program to install. Open `design/gui/index.html` to look at it without installing.
The [mockup map](mockup-map.md) lists every screen, and where each requirement is shown.

**One to one:** the page is made from pictures of the real Qt windows and the true positions of
their parts. Each part also stores what it does, which tool does the work, and its
requirement.

| Checked | How |
|---|---|
| Every button leads to a window that exists | All links clicked in a browser, with no error |
| No text is cut off at normal size | Measured in each window and page |
| The guide works | Followed in a clean environment, with Python 3.12 and 3.13 |

| Still to do | Now |
|---|---|
| Trying it with people | Not done |
| Keyboard and screen-reader check | Not done. Pictures cannot show it, but `--show` can |
| Solver settings beyond the common ones | About ten per tool. The program will read the full list from each tool |

## What the mockup must contain

Start screen, all eight pages, every menu, the five editors, tool manager, cluster
settings, and jobs. Each is shown empty, in normal use, busy, with an error, and with a
missing tool, in both themes, on a laptop and a large screen.

**How it is made:** a real Qt window with sample data and no simulation code. It shows
true menus, docking, and text size, which a drawing cannot.

**How it is judged:** five typical tasks tried by users who did not design it, such as
"find why this study will not run".

## Designs

```{spec} Eight-page desktop window
:id: DES-GUI-001
:status: proposed
:links: REQ-START-001, REQ-START-002

One window with eight pages, a shared outline, 3D view, details panel, and lower tabs.
```

```{spec} Forms built from the catalogue
:id: DES-GUI-002
:status: proposed
:links: REQ-PHY-002

Settings for solver features are generated from the capability catalogue. Common ones get
hand-made guided forms on top.
```

```{spec} Problems panel
:id: DES-GUI-003
:status: proposed
:links: REQ-RUN-005, REQ-REP-001, REQ-MESH-002

One list of everything that blocks or weakens a study. Each entry selects its item and
offers a fix where one exists.
```

```{spec} Usable without mouse or colour
:id: DES-GUI-004
:status: proposed
:links: REQ-START-004

Keyboard use, scaling, contrast, and names for screen readers are checked on every page of
the mockup and by automatic tests.
```
