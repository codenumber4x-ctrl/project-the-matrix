# Desktop GUI design

This is the written design. The mockup in `design/gui/` follows it, and both need approval
before GUI code starts.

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
| BUILD   MESH   PHYSICS   DEVICES   STUDY   RESULTS   RENDER                |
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

Status icons: complete, warning, missing information, out of date, running, failed. Each
has its own shape, not only a colour.

## Pages

| Page | Main actions | Uses |
|---|---|---|
| Build | Import, repair, arrange parts, joints, materials, environment | Open CASCADE, Manifold, OpenUSD |
| Mesh | Create meshes, layers, quality view, fibre directions | fTetWild, Netgen, optional Gmsh |
| Physics | Physics per region, conditions, detail level, custom equations | Capability catalogue |
| Devices | Place sensors and actuators, circuit editor, controllers | Our device library, SUNDIALS |
| Study | Steps, coupling, solver settings, resources, run | Engine, all solvers |
| Results | Filters, plots, signals, comparison, fitting, reports | ParaView, PyMC |
| Render | Cameras, lights, materials, image and film settings, sound playback | Mitsuba 3, Optiland |

Users may move between pages freely. Pages are not forced steps.

## Menus

| Menu | Contents |
|---|---|
| File | New, open, recent, save a copy, import, export, package project, settings, quit |
| Edit | Undo, redo, history, cut, copy, paste, rename, find, select by rule |
| View | Panels, layouts, camera views, sections, units shown, theme, full screen |
| Tools | Tool manager, plugins, clusters, equation editor, circuit editor, material library, Python console |
| Help | Guides, examples, reference, licences, system check, report a problem |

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

| File in `design/gui/` | Shows |
|---|---|
| `main_window.ui` | All menus, the outline, seven pages, their settings, and seven lower tabs |
| `start.ui`, `settings.ui`, `tool_manager.ui`, `jobs_and_clusters.ui` | Start, settings, tools, jobs |
| `material_editor.ui`, `equation_editor.ui`, `circuit_editor.ui`, `raw_file.ui`, `fitting.ui` | Editors |
| `index.html` | Clickable page made from the files above. Open it in a browser |
| `screens/` | Pictures of every window, in the dark and light themes |
| `build_mockup.py` | Makes the page and pictures again after a change |

**To change it:** open a `.ui` file with `designer`, edit, save, and run `build_mockup.py`.
Press Ctrl+R in Designer to try the window.

**One to one:** the page is made from pictures of the real Qt windows and the true positions of
their parts. Each part also stores what it does, which tool does the work, and its
requirement.

| Still to draw | Now |
|---|---|
| Empty, busy, error, and missing-tool versions of each page | One normal state, with sample warnings |
| Large-screen and laptop layouts | 1440 by 900 only |
| Windows behind the remaining menu entries, such as Plugins and Import | Named only |
| Study steps as a connected diagram | List only |
| Keyboard and screen-reader check | Not done |

## What the mockup must contain

Start screen, all seven pages, every menu, the five editors, tool manager, cluster
settings, and jobs. Each is shown empty, in normal use, busy, with an error, and with a
missing tool, in both themes, on a laptop and a large screen.

**How it is made:** a real Qt window with sample data and no simulation code. It shows
true menus, docking, and text size, which a drawing cannot.

**How it is judged:** five typical tasks tried by users who did not design it, such as
"find why this study will not run".

## Designs

```{spec} Seven-page desktop window
:id: DES-GUI-001
:status: proposed
:links: REQ-START-001, REQ-START-002

One window with seven pages, a shared outline, 3D view, details panel, and lower tabs.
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
