<!-- Written by build_modules.py from source/. Change the source, not this page. -->

# Desktop application

The native window. It sends commands and shows results. It holds no physics.

| | |
|---|---|
| Runs | As its own process, `matrix` |
| Folder | `apps/desktop/` |
| Written in | C++20, Qt 6, ParaView |
| Modules | 13 |
| Functions | 67 |

(app)=
## Start and session: `app`

Starts the program, connects to the engine, and brings back unsaved work.

**Files:** `main.cpp`, `session.cpp`  
**For:** {need}`REQ-START-002`, {need}`REQ-START-003`, {need}`REQ-START-007`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `main(args: list[str]) -> int` | Starts the window, or explains that there is no screen | [`app.connect_engine`](desktop.md#app), [`registry.list_tools`](manager.md#registry), [`app.show_start`](desktop.md#app), [`app.start_without_plugins`](desktop.md#app) |  |
| `connect_engine() -> EngineLink` | Finds a running engine or starts one | [`service.serve`](engine.md#service) | E-ENGINE |
| `show_start(tools: list[ToolState]) -> None` | Shows recent projects, examples, and missing tools | [`project.recent_projects`](core.md#project) |  |
| `open_project_window(path: Path) -> None` | Asks for trust if needed, opens the project, lists problems | [`trust.is_trusted`](core.md#trust), [`commands.execute`](core.md#commands), [`project.open_project`](core.md#project), [`registry.compare_lock`](manager.md#registry) | E-FORMAT, E-VERSION |
| `recover_work(path: Path) -> bool` | Offers automatic saves after a crash | [`project.list_autosaves`](core.md#project) |  |
| `close_project() -> bool` | Asks about unsaved changes. Runs go on in the engine | [`project.save_project`](core.md#project) |  |
| `start_without_plugins() -> None` | For finding a fault. Also: matrix --no-plugins | [`plugins.turn_off`](manager.md#plugins) |  |

**Used by:** [view_tools](desktop.md#view-tools)

(pages)=
## Pages: `pages`

Eight pages, one for each kind of work: Build, Mesh, Physics, Devices, Study, Results, World, Render.

**Files:** `pages/build.cpp`, `pages/mesh.cpp`, `pages/physics.cpp`, `pages/devices.cpp`, `pages/study.cpp`, `pages/results.cpp`, `pages/world.cpp`, `pages/render.cpp`  
**For:** {need}`REQ-START-004`, {need}`REQ-START-005`, {need}`REQ-EDIT-001`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `open_page(name: PageName) -> None` | Shows a page and restores its layout | [`layout.restore_layout`](desktop.md#layout), [`pages.show_state`](desktop.md#pages) |  |
| `show_state(page: PageName) -> PageState` | Normal, empty, busy, error, or missing tool | [`project.problems`](core.md#project), [`registry.list_tools`](manager.md#registry) |  |
| `select_item(id: ItemId) -> None` | One selection, shared by the 3D view, outline, and details | [`view3d.highlight`](desktop.md#view3d), [`forms.build_form`](desktop.md#forms) |  |
| `refresh_outline(change: ChangeEvent) -> None` | Updates the part tree and its status icons | [`project.list_items`](core.md#project) |  |
| `run_action(action: ActionName) -> None` | Turns a button into one command | [`commands.execute`](core.md#commands) |  |
| `filter_outline(words: str) -> list[ItemId]` | By name, kind:, state:, or tag: | [`project.list_items`](core.md#project) |  |

**Used by:** [notices](desktop.md#notices), [problems](desktop.md#problems)

(forms)=
## Settings forms: `forms`

Built from the catalogue, so a new tool gets its forms without new window code.

**Files:** `forms/form_builder.cpp`, `forms/unit_field.cpp`, `forms/curve_editor.cpp`  
**For:** {need}`REQ-PHY-002`, {need}`REQ-TOOL-001`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `build_form(feature: Feature) -> Form` | Draws one field for each setting a tool reports | [`catalogue.find_feature`](adapters.md#catalogue) |  |
| `read_field(field: Field) -> Quantity` | Reads a value with its unit, and shows a mistake at once | [`units.parse_quantity`](core.md#units) | E-UNIT |
| `explain_setting(setting: Setting) -> str` | Meaning, limits, default, and link to the tool's manual | [`catalogue.find_feature`](adapters.md#catalogue) |  |
| `switch_depth(depth: guided\|full\|raw) -> None` | Changes between common settings, all settings, and the tool's own file | [`contract.render_input`](adapters.md#contract) |  |
| `apply_form(form: Form) -> None` | Sends the changed values as one undoable command | [`commands.execute`](core.md#commands) |  |

**Used by:** [pages](desktop.md#pages)

(view3d)=
## 3D view: `view3d`

Quick view of shapes, meshes, and results. Never used as an eye picture.

**Files:** `view/scene_view.cpp`, `view/results_view.cpp`, `view/pick.cpp`  
**For:** {need}`REQ-VIEW-001`, {need}`REQ-MESH-002`, {need}`REQ-VIEW-007`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `draw_scene(scene: SceneId, time: s) -> None` | Draws shapes at one moment | [`scene.read_display_shapes`](core.md#scene), [`reader.follow_surface`](results.md#reader), [`view_tools.set_visibility`](desktop.md#view-tools) |  |
| `draw_field(run: RunId, field: FieldName, time: s) -> None` | Colours the body by a result | [`reader.open_run`](results.md#reader), [`paraview.load_result`](adapters.md#paraview) |  |
| `apply_filter(name: str, settings: dict) -> FilterId` | Adds any ParaView filter, by its own name | [`paraview.call`](adapters.md#paraview) |  |
| `pick(point: ScreenPoint) -> ItemId` | Finds the part, region, or element under the pointer | [`project.find_item`](core.md#project) |  |
| `highlight(id: ItemId) -> None` | Marks the selection |  |  |
| `save_picture(path: Path, size: Pixels) -> None` | Saves the view, marked as a quick view | [`origin.stamp`](results.md#origin) |  |
| `connect_server(cluster: ClusterId) -> None` | Shows large results from the cluster | [`ssh.open_tunnel`](engine.md#ssh) | E-SSH |
| `show_label(comment: Comment) -> None` | Text, value, and time beside a point | [`reader.value_at`](results.md#reader) |  |

**Used by:** [pages](desktop.md#pages), [plots](desktop.md#plots), [view_tools](desktop.md#view-tools)

(world-page)=
## World controls: `world_page`

Steps the robot through its surroundings and shows what it sees, hears, and feels.

**Files:** `pages/world.cpp`, `view/senses_panel.cpp`  
**For:** {need}`REQ-WLD-001`, {need}`REQ-WLD-002`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `press_step(dt: s) -> None` | Moves the world on by one step | [`service.world_step`](engine.md#service) |  |
| `press_run_until(condition: Condition) -> None` | Runs to a time, contact, or sound | [`service.world_step`](engine.md#service) |  |
| `go_back(time: s) -> None` | Opens a saved moment and offers a new branch | [`service.world_branch`](engine.md#service) |  |
| `drive_by_hand(command: MuscleCommand) -> None` | Sends commands with keys or sliders, and records them | [`service.send_input`](engine.md#service) |  |
| `show_senses(moment: WorldMoment) -> None` | Eye picture, ear signal, touch, and commands with their delays | [`reader.read_signal`](results.md#reader) |  |

(plots)=
## Plots, sound, and timeline: `plots`

Curves, sound, and the shared time.

**Files:** `panels/plot.cpp`, `panels/sound_player.cpp`, `panels/timeline.cpp`  
**For:** {need}`REQ-VIEW-001`, {need}`REQ-VIEW-002`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `plot(signals: list[SignalId]) -> PlotId` | Draws curves with units | [`reader.read_signal`](results.md#reader) |  |
| `play_sound(signal: SignalId) -> None` | Plays at a safe level, and shows the true loudness | [`reader.read_signal`](results.md#reader) |  |
| `set_time(time: s) -> None` | Moves every view to one moment | [`view3d.draw_scene`](desktop.md#view3d) |  |
| `export_table(plot: PlotId, path: Path) -> None` | Saves curves as CSV, with units | [`origin.stamp`](results.md#origin) |  |

(console)=
## Python console and recorder: `console`

Shows each action as a Python line and runs scripts.

**Files:** `panels/console.cpp`, `panels/python_watch.cpp`  
**For:** {need}`REQ-START-001`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `show_as_python(command: Command) -> str` | Writes the Python line for an action | [`history.as_python`](core.md#history) |  |
| `run_script(path: Path) -> int` | Runs a script against the open project, after a trust check | [`trust.is_trusted`](core.md#trust), [`project_api.open`](python.md#project-api) |  |
| `stop() -> None` | Ends the lines that run now. The window stays usable meanwhile |  |  |

**Used by:** [macros](desktop.md#macros)

(tool-window)=
## Tool windows: `tool_window`

Every function of every tool, and the tool's own window when it has one.

**Files:** `windows/tool_functions.cpp`, `windows/raw_editor.cpp`  
**For:** {need}`REQ-TOOL-001`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `list_functions(tool: ToolName) -> list[Feature]` | All functions and settings, grouped as the tool groups them | [`catalogue.list_features`](adapters.md#catalogue) |  |
| `call_from_form(tool: ToolName, function: str, values: dict) -> CallResult` | Runs one function | [`commands.execute`](core.md#commands) |  |
| `edit_raw(tool: ToolName, file: Path) -> None` | Edits the tool's own file, and marks lines changed by hand | [`contract.render_input`](adapters.md#contract), [`contract.read_raw`](adapters.md#contract) |  |
| `open_native(tool: ToolName) -> None` | Opens the tool's own window on a copy | [`contract.open_window`](adapters.md#contract) |  |

(problems)=
## Problems and errors: `problems`

Says what happened, where, the likely cause, and what to do.

**Files:** `panels/problems.cpp`, `windows/error_window.cpp`  
**For:** {need}`REQ-RUN-005`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `show_problems(list: list[Problem]) -> None` | Lists problems. Each one selects its item | [`pages.select_item`](desktop.md#pages) |  |
| `show_error(error: MatrixError) -> None` | Opens the error window with its next steps | [`failures.suggest`](engine.md#failures) |  |
| `make_problem_report(error: MatrixError) -> Path` | Text for the user to read, edit, and send. Nothing is sent by itself | [`privacy.remove_private`](core.md#privacy), [`logs.collect`](core.md#logs) |  |

(layout)=
## Layout and settings: `layout`

Panels, theme, text size, keys, and language.

**Files:** `layout.cpp`, `windows/settings.cpp`  
**For:** {need}`REQ-START-004`, {need}`REQ-START-006`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `restore_layout(page: PageName) -> None` | Puts panels where the user left them | [`settings.read_setting`](core.md#settings) |  |
| `set_theme(theme: dark\|light, text_scale: float) -> None` | Changes colour and size at once | [`settings.write_setting`](core.md#settings) |  |
| `bind_key(action: ActionName, key: KeySequence) -> None` | Changes a shortcut, and warns of a double use | [`settings.write_setting`](core.md#settings) |  |
| `search_settings(words: str, changed_only: bool) -> list[Setting]` | Finds settings on every page | [`settings.changed_settings`](core.md#settings), [`catalogue.list_features`](adapters.md#catalogue) |  |
| `show_news(since: str) -> list[str]` | Changes since the user's last version. Those that can alter results stand apart |  |  |

**Used by:** [macros](desktop.md#macros), [pages](desktop.md#pages)

(view-tools)=
## Selecting and looking: `view_tools`

What a click selects, what is shown, and from where. Nothing here changes the project.

**Files:** `view/view_bar.cpp`, `view/saved_views.cpp`  
**For:** {need}`REQ-EDIT-002`, {need}`REQ-VIEW-006`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `set_pick(kind: PickKind, area: click\|box\|lasso) -> None` | What a click or drawn area selects |  |  |
| `select_area(area: ScreenArea) -> Selection` | All items inside the drawn area | [`selection.pick_in_area`](geometry.md#selection), [`view3d.highlight`](desktop.md#view3d) |  |
| `set_visibility(items: Selection, show: bool) -> None` | Shows or hides in this view only. Studies keep every part |  |  |
| `set_style(style: solid\|see_through\|wireframe\|with_mesh, items: Selection) -> None` | How parts are drawn |  |  |
| `fit(items: Selection) -> None` | Shows all, or moves to the selection |  |  |
| `previous_view() -> None` | Back to the view before |  |  |
| `save_view(name: str) -> SavedView` | Camera, hidden parts, colours, and time | [`commands.execute`](core.md#commands) |  |
| `go_to_view(name: str) -> None` | Opens a saved view, on any run | [`project.find_item`](core.md#project), [`view3d.draw_scene`](desktop.md#view3d) |  |
| `link_views(views: list[FilterId], what: camera\|time\|both) -> None` | Turns, zooms, and moves in time together |  |  |
| `open_window(view: str) -> None` | Second window on the same project | [`app.main`](desktop.md#app) |  |
| `take_apart(distance: float) -> None` | Moves layers apart in the view: skin, muscles, bones. Later version |  |  |
| `show_handles(item: ItemId, axes: AxesId, snap: Snap) -> None` | Move and rotate handles | [`scene.snap`](core.md#scene), [`commands.execute`](core.md#commands) |  |

**Used by:** [view3d](desktop.md#view3d)

(macros)=
## Macros: `macros`

Repeats work without writing code. A macro is an ordinary Python script in the project or user folder.

**Files:** `panels/macros.cpp`  
**For:** {need}`REQ-EDIT-005`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `record(name: str) -> Path` | Records the next actions as a script | [`history.as_python`](core.md#history), [`files.write_safely`](core.md#files) |  |
| `run_macro(name: str) -> int` | Runs it, after a trust check | [`console.run_script`](desktop.md#console) |  |
| `add_button(name: str, page: PageName, key: KeySequence) -> None` | Puts a macro on a page or key | [`layout.bind_key`](desktop.md#layout), [`settings.write_setting`](core.md#settings) |  |

(notices)=
## Notifications: `notices`

Keeps messages until they are read. Nothing covers the work.

**Files:** `panels/notices.cpp`  
**For:** {need}`REQ-START-007`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `show_notice(event: RunEvent) -> None` | Adds one message, and tells the desktop system if allowed | [`settings.read_setting`](core.md#settings) |  |
| `open_notice(event: RunEvent) -> None` | Goes to the run or item | [`pages.open_page`](desktop.md#pages) |  |
