<!-- Written by build_modules.py from source/. Change the source, not this page. -->

# Command line

A thin layer. It holds no rules or calculations.

| | |
|---|---|
| Runs | As its own process, `matrix COMMAND` |
| Folder | `apps/cli/` |
| Written in | Python, Typer |
| Modules | 4 |
| Functions | 22 |

(cli-main)=
## Entry and output: `cli_main`

Reads the command, calls Python, and prints text or JSON.

**Files:** `main.py`, `output.py`, `answers.py`  
**For:** {need}`REQ-START-001`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `run(argv: list[str]) -> int` | Finds the command, runs it, returns an exit code | [`verbs.do_command`](cli.md#verbs), [`tool_cmd.do_tool`](cli.md#tool-cmd) |  |
| `print_result(value: Any, json: bool) -> None` | Text for people, JSON for programs |  |  |
| `show(command: str, value: dict, notes: list[Problem], json: bool) -> None` | Any answer as text or JSON. A run that failed and a check that was not passed end with their exit code | [`cli_main.print_result`](cli.md#cli-main) |  |
| `exit_code(error: MatrixError) -> int` | 0 good, 1 fault, 2 wrong command, 3 check failed, 4 solver failed, 5 tool missing |  |  |
| `ask(question: str, yes: bool) -> bool` | Asks before deleting, unless --yes is given |  | E-DECLINED |

(verbs)=
## Single commands: `verbs`

One short command for each common task. All are listed in the command table. Options and help are made from what the core says about each command.

**Files:** `table.py`, `build.py`, `send.py`, `verbs.py`  
**For:** {need}`REQ-START-001`, {need}`REQ-RUN-005`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `do_command(name: str, options: dict) -> Any` | Turns words into one project or engine call | [`project_api.open`](python.md#project-api), [`project_api.do`](python.md#project-api), [`study_api.run`](python.md#study-api) |  |
| `add_commands() -> None` | Makes a command from each line of the table | [`commands.list_commands`](core.md#commands), [`verbs.do_command`](cli.md#verbs) |  |
| `open_session(command: str) -> Project` | With the project of the current folder, or one above it | [`project_api.open`](python.md#project-api) | E-NOTFOUND, E-LOCKED |
| `do_import(file: Path, kind: ImportKind, units: str) -> ImportReport` | Shapes, robots, whole environments, or results | [`project_api.import_file`](python.md#project-api) |  |
| `do_mesh(source: Path, target: Path, options: dict) -> Quality` | matrix mesh scan.stl -o scan.msh works alone. Without a file it meshes the project | [`file_api.mesh`](python.md#file-api), [`project_api.do`](python.md#project-api) | E-READ, E-MESH |
| `do_convert(source: Path, target: Path) -> ExportReport` | matrix convert room.fbx room.usda | [`file_api.convert`](python.md#file-api) | E-EXPORT |
| `do_export(item: str, target: Path) -> ExportReport` | Shape, environment, mesh, results, or a solver's case | [`project_api.export_file`](python.md#project-api) | E-EXPORT |
| `do_run(study: str, on: ClusterId) -> RunId` | Checks, then runs here or on a cluster | [`study_api.check`](python.md#study-api), [`study_api.run`](python.md#study-api) |  |
| `do_world(action: walk, step: s, until: Condition, start: s) -> RunId` | Steps the robot without a window | [`world_api.step`](python.md#world-api), [`world_api.run_until`](python.md#world-api), [`world_api.branch`](python.md#world-api) |  |
| `do_render(study: str, camera: CameraId) -> Path` | Makes pictures or a film in memory, with no screen | [`results_api.render`](python.md#results-api) |  |
| `do_logs(run: RunId, follow: bool) -> None` | Prints progress and solver messages | [`study_api.log`](python.md#study-api), [`study_api.watch`](python.md#study-api) |  |
| `do_doctor() -> list[Problem]` | Checks the computer, tools, and licences | [`registry.check_computer`](manager.md#registry) |  |

**Used by:** [cli_main](cli.md#cli-main)

(tool-cmd)=
## Tool commands: `tool_cmd`

Every function of every tool.

**Files:** `table.py`  
**For:** {need}`REQ-TOOL-001`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `do_tool(action: list\|describe\|search\|get\|set\|call\|open\|link, tool: ToolName, rest: list[str]) -> Any` | The matrix tool commands | [`tools_api.describe`](python.md#tools-api), [`tools_api.option`](python.md#tools-api), [`tools_api.call_function`](python.md#tools-api) |  |
| `do_exec(tool: ToolName, args: list[str]) -> int` | Runs the tool directly with its own arguments | [`tools_api.run_native`](python.md#tools-api) |  |

**Used by:** [cli_main](cli.md#cli-main)

(script-cmd)=
## Script command: `script_cmd`

Main way for repeated and large work.

**Files:** `script.py`  
**For:** {need}`REQ-START-001`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `do_python(file: Path, window: bool) -> int` | Runs a script, or opens a console, with the project of the current folder as project | [`trust.is_trusted`](core.md#trust), [`project_api.open`](python.md#project-api) |  |
| `open_window(project: Path) -> None` | matrix FILE. Without a screen it says so, and lists the commands |  |  |
| `do_history(as_python: bool) -> str` | Writes past actions as a script | [`history.as_python`](core.md#history) |  |
