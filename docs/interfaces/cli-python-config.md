# Command line, Python, and configuration

This page is the plan. **What works now:** every command of the core that has code also has its command here, and
its word in Python. `matrix --help` lists them, and a command without code is not listed. `examples/README.md` shows the
most common ones.

## Command line

There are two ways to work without the window, and both reach every function:

1. **Scripts.** Record what you do in the window, or write Python, then run the file. This
   is the main way for repeated and large work.
2. **Single commands.** One short command for each common task.

### Start

| Command | Does |
|---|---|
| `matrix` | Opens the window |
| `matrix arm.matrix` | Opens the window on a project |
| `matrix --help` | Lists all commands |

On a computer without a screen, the first two explain this, list the commands, and end with
code 2. They never fail silently.

All other commands use the project of the current folder, or of one above it. `matrix check`, `mesh -o`, `repair -o`,
`convert`, and `view` work on single files and need no project.

To go back to an automatic save of a damaged project: `matrix arm.matrix --autosave latest`.

### Scripts

| Command | Does |
|---|---|
| `matrix python study.py` | Runs a script without the window |
| `matrix python study.py --window` | Runs a script and shows it in the window |
| `matrix python` | Opens an interactive Python console |
| `matrix history --as-python` | Writes the project's past actions as a script |

In the window, **Edit > History > Copy as Python** gives the same script, and **Tools >
Python console** runs one. Moving the view and showing or hiding a part are not recorded,
because they do not change the project.

### Single commands

| Group | Commands |
|---|---|
| Project | `new`, `info`, `trust`, `set`, `history`, `undo`, `redo`, `revert`, `package` |
| Items | `rename`, `duplicate`, `delete`, `suppress`, `tag`, `comment`, `take`, `find-files` |
| Files alone or in a project | `import`, `refresh`, `convert`, `export`, `view`, `check` |
| Shapes and mesh | `add`, `combine`, `move`, `joint`, `axes`, `region`, `repair`, `mesh`, `fibres` |
| Physics and devices | `material`, `physics`, `device` |
| Run | `study`, `check`, `run`, `world`, `sweep`, `status`, `watch`, `logs`, `stop`, `continue` |
| Results | `results`, `plot`, `compare`, `fit`, `camera`, `render`, `realism`, `report`, `views` |
| Clusters | `cluster add`, `cluster test`, `fetch` |
| Library | `library list`, `library add` |
| Tools | `tool list`, `tool describe`, `tool search`, `tool get`, `tool set`, `tool call`, `tool open`, `tool link`, `install`, `update`, `remove`, `plugin` |
| Help and settings | `doctor`, `settings`, `unit`, `exec` |

Every command with its inputs, its way back, and its Python form is in the [command
list](../modules/commands.md).

`matrix exec febio -- -i model.feb` runs a tool directly on its own file. The `tool` commands
reach every function and setting of every tool, and Python has the same under `mx.tools`. See
[controlling every tool](../components/tool-control.md).

### One study from start to finish

```bash
matrix new arm && cd arm.matrix
matrix import ~/models/arm.step
matrix import ~/rooms/office.usda --as environment
matrix repair --max-change 1mm
matrix mesh
nano studies/lift.yaml                   # or matrix set, or a script
matrix check lift
matrix run lift                          # add --on lab for a cluster
matrix logs lift
matrix results lift
matrix plot lift --value force
matrix render lift --camera front
matrix report lift
```

The project is an ordinary folder, so `ls`, `cat`, and `git diff` work on it. Large results
are binary, and open in the window, in ParaView, or in Python.

### Rules for every command

- `--help` explains it, and `--json` gives output for other programs: the answer, and its warnings under `notes`.
  Numbers are in SI units.
- Results go to the output, and progress and warnings to the error stream.
- A command that deletes or replaces something asks first, unless `--yes` is given.
- A file without units makes the command ask, or needs `--units mm`.

| Exit code | Meaning |
|---|---|
| 0 | Success |
| 1 | Unexpected fault |
| 2 | Wrong command or option, or no screen |
| 3 | A check stopped the run |
| 4 | A solver failed |
| 5 | A tool is missing |

### What needs the window

Turning the model by hand, clicking a face, and painting sensors on skin. In text, regions
have names, such as `biceps.origin`.

### How it is built

Every change is saved at once and can be undone with `matrix undo`, also in another terminal and in the window. A
study stands for its last run, so `matrix results lift` works.

The commands are a thin Python layer made with Typer. A table says which words stand for which command of the core.
Options, help, and checks come from the core. Each one sends a named command to the
core, exactly as a button does. No rule or calculation lives in the command line itself.

## Python

```python
import matrix as mx

arm = mx.open("arm.matrix")
arm["biceps"].activation = 0.6

run = arm.studies["flex"].run(cores=16)
print(run["biceps"].stress.max())
```

Values carry units. So far, results come as plain numbers in SI units. The same functions work in the console inside
the desktop application, in a script, and on a cluster.

| Word | Gives |
|---|---|
| `mx.new("arm")`, `mx.open("arm.matrix")`, `mx.current()` | A project |
| `arm["biceps"]`, `arm.parts`, `arm.meshes`, `arm.materials`, `arm.studies`, `arm.runs` | Its items, by name or ID |
| `item.name`, `item.tags`, `item.density = "1060 kg/m^3"`, `lift["steps[0].solver"]` | Any value of an item, to read and to change |
| `arm.import_file(...)`, `part.mesh(...)`, `arm.add_study(...)`, `study.check()`, `study.run()` | The work, step by step |
| `run["biceps"].stress`, `run.find(...)`, `run.picture(...)`, `run.plot(...)`, `run.checks()` | Results |
| `arm.undo()`, `arm.redo()`, `arm.history()` | Earlier states |
| `mx.tools.febio`, `mx.results.open_run(...)`, `mx.settings`, `mx.doctor()` | Tools, a run in any folder, your settings, and this computer |
| `arm.execute("RenameItem", {...})` | Any command by its name. The history of the window shows this form |

`matrix python` opens a console with `mx` and the project of the current folder as `project`. `matrix python study.py`
runs a script with the same two. A script inside a project that you do not trust is refused.

## Configuration

Projects and studies are YAML files, described in
[projects, files, and formats](../architecture/data-and-files.md). A cluster has its own
file, kept in the user's settings and not in the project:

```yaml
name: lab-cluster
host: login.example.org
scheduler: slurm
partition: compute
scratch: /scratch/$USER
container: apptainer
```

It holds no passwords. Login uses the user's existing SSH set-up.

### A study with several parts

A study file with `parts` holds everything in our own words. What only one tool has stands under the name of that
tool, so nothing of ours is lost when the solver is changed.

```yaml
format: 1
study: press
parts:
  - {item: part-1}                       # with the material that it has in the project
  - {item: part-2, rigid: true}
curves:
  ramp: {points: [[0 s, 0], [1 s, 1]]}   # times of the whole study
conditions: []                           # what acts in every step
steps:
  - id: press
    solver: febio
    physics: structure
    end_time: 1 s
    settings: {steps: 10}
    conditions:
      - {kind: hold, name: foot, where: knee}
      - {kind: load, name: weight, where: hip, value: [0 N, 0 N, -100 N], over_time: ramp}
      - {kind: contact, name: joint, where: [knee, plate], how: tied}
      - {kind: feature, name: own, where: hip, febio: {feature: load/pressure, pressure: 1 kPa}}
outputs:
  values: [movement, stress]
  every: 0.1 s                           # or every_steps: 2, or at: [0.2 s, 1 s]
  febio: [strain energy density]
```

`where` names regions or whole parts. A region is a file in `regions/` with its rules. It holds no numbers of a mesh,
so it is found again after a new mesh, and a warning says what was lost. Kinds of conditions are hold, move, load,
pressure, contact, spring, gravity, temperature, and speed, and a solver may add its own. The check names those that the
chosen solver does not know. The end is always saved.

## Compared with other tools

| Tool | Works well | Falls short | What we do |
|---|---|---|---|
| Blender | Whole program scriptable in Python; runs without a window | Binary project files are hard to compare | Same Python reach, text project files |
| ANSYS Workbench | Clear study status; records actions as a script and [runs it without a window](https://ansyshelp.ansys.com/public/Views/Secured/corp/v271/en/wb2_js/wb2js_cmdlineexec.html) | Files are meant to be managed only through the program; no single command per task found | The same recording, an open folder, and single commands |
| Unreal Engine | Strong plugins and command-line tools | Large binary assets need special version control | Text settings, large files kept apart |
| DaVinci Resolve | Clear pages | Projects kept in a database by default | Pages, with ordinary folders |
| ParaView | Records actions as Python | No project or physics set-up | We add both |

## Designs

```{spec} Command line and Python equal the GUI
:id: DES-CLI-001
:status: approved
:links: REQ-START-001, REQ-OUT-001

A test compares the list of commands in the core with those reachable from each
interface, and fails if one is missing.
```

```{spec} Record and replay without a window
:id: DES-CLI-002
:status: approved
:links: REQ-START-001, REQ-OUT-001

Every change made in the window can be written as a Python script. Running that script
without a window gives the same project and the same result.
```

```{spec} One command per task
:id: DES-CLI-003
:status: approved
:links: REQ-START-001, REQ-RUN-005

Each common task has one command, with help, output for programs, and a fixed set of exit
codes, so other scripts can react to a failure.
```

```{spec} Clear without a screen
:id: DES-CLI-004
:status: approved
:links: REQ-START-002, REQ-RUN-003

On a computer without a screen, every command works, and pictures are drawn in memory. A
request for the window is answered with an explanation.
```
