<!-- Written by build_modules.py from source/. Change the source, not this page. -->

# Tools, plugins, and starter library

What is installed and available.

| | |
|---|---|
| Runs | inside the window, command line, Python, and engine |
| Folder | `core/manager/` |
| Written in | Python |
| Modules | 4 |
| Functions | 20 |

(registry)=
## Tool manager: `registry`

Finds, installs, tests, and removes tools.

**Files:** `registry.py`, `environments.py`  
**For:** {need}`REQ-START-002`, {need}`REQ-OUT-003`, {need}`REQ-OUT-004`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `list_tools() -> list[ToolState]` | Installed, missing, broken, or the user's own copy |  |  |
| `install(tool: ToolName) -> ToolState` | Fixed version, own environment, small known test, then its feature list | [`registry.verify_download`](manager.md#registry), [`registry.test_tool`](manager.md#registry), [`catalogue.build`](adapters.md#catalogue), [`catalogue.compare_with_tool`](adapters.md#catalogue), [`network.connect`](manager.md#network) | E-INSTALL |
| `update(tool: ToolName) -> ToolState` | A newer version beside the old one. Existing projects keep theirs | [`registry.install`](manager.md#registry), [`registry.compare_lock`](manager.md#registry) | E-INSTALL |
| `remove(tool: ToolName) -> None` | Projects keep their settings for it |  |  |
| `link_own(tool: ToolName, path: Path) -> ToolState` | Uses the user's own copy | [`registry.test_tool`](manager.md#registry) | E-VERSION |
| `test_tool(tool: ToolName) -> TestResult` | Runs one small case with a known answer | [`process.start_process`](engine.md#process), [`catalogue.set_label`](adapters.md#catalogue) |  |
| `verify_download(file: Path, hash: Hash) -> bool` | Refuses a changed file | [`files.fingerprint`](core.md#files) |  |
| `find_environment(tool: ToolName) -> ToolEnv` | Where it lives, and how to start it |  | E-MISSING |
| `compare_lock(project: Project) -> list[Problem]` | Versions wanted against versions present |  |  |
| `check_computer() -> list[Problem]` | System, graphics, disk, tools | [`network.test_connection`](manager.md#network) |  |

**Used by:** [app](desktop.md#app), [origin](results.md#origin), [pages](desktop.md#pages), [preflight](engine.md#preflight), [process](engine.md#process), [tools_api](python.md#tools-api), [verbs](cli.md#verbs)

(plugins)=
## Plugins: `plugins`

Solvers, materials, devices, importers, panels, and reports made by others.

**Files:** `plugins.py`, `plugin_host.py`  
**For:** {need}`REQ-START-002`, {need}`REQ-OUT-002`, {need}`REQ-START-007`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `load_plugin(name: str) -> Plugin` | Reads its card, starts it in its own process | [`process.start_process`](engine.md#process), [`trust.is_trusted`](core.md#trust), [`plugins.call_plugin`](manager.md#plugins) | E-PLUGIN |
| `call_plugin(plugin: Plugin, function: str, values: dict) -> Any` | With a time limit |  | E-PLUGIN |
| `make_plugin(kind: PluginKind, folder: Path) -> Path` | A small example to start from |  |  |
| `turn_off(names: list[str]) -> None` | One, several, or all | [`settings.write_setting`](core.md#settings) |  |
| `find_faulty(fault_is_back: bool) -> list[str]` | Halves the list each round until one is left | [`plugins.turn_off`](manager.md#plugins) |  |

**Used by:** [app](desktop.md#app), [rule](devices.md#rule), [runtime](devices.md#runtime)

(starter)=
## Starter library: `starter`

Rooms, streets, objects, and materials with physical values.

**Files:** `starter.py`  
**For:** {need}`REQ-ENV-004`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `search(words: str) -> list[Card]` | By name, kind, or size |  |  |
| `place_item(card: Card, pose: Pose) -> ItemId` | Puts it in the scene, with its materials | [`scene.add_layer`](core.md#scene), [`materials.save_material`](core.md#materials) |  |
| `check_card(card: Card) -> list[Problem]` | Licence, source, size, closed shape, materials | [`repair.find_problems`](geometry.md#repair) |  |

(network)=
## Network: `network`

One place for every connection: tools, clusters, and mail.

**Files:** `network.py`  
**For:** {need}`REQ-START-007`, {need}`REQ-OUT-004`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `connect(host: str) -> Channel` | Uses the user's proxy, certificate, and time limit. Certificates are always checked | [`settings.read_setting`](core.md#settings) | E-NET |
| `test_connection() -> list[Problem]` | Tries each place that is needed | [`network.connect`](manager.md#network) |  |

**Used by:** [notify](engine.md#notify), [registry](manager.md#registry)
