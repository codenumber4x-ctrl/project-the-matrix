# Command line, Python, and configuration

All names here are proposals.

## Command line

| Command | Does |
|---|---|
| `matrix` | Opens the desktop application |
| `matrix new arm` | Creates a project |
| `matrix import arm.step` | Imports a model |
| `matrix mesh` | Builds the meshes |
| `matrix check touch` | Runs the preflight checks only |
| `matrix run touch --on cluster` | Runs a study |
| `matrix status`, `matrix stop` | Follows or stops jobs |
| `matrix render touch --camera front` | Makes images |
| `matrix tools`, `matrix install febio` | Lists or installs tools |
| `matrix tools link openfoam /opt/openfoam` | Uses a tool that is already installed |
| `matrix doctor` | Checks the computer and the installation |
| `matrix exec febio -- -i model.feb` | Runs a tool directly |

Every command has `--help`, `--json` for scripts, and exit code 0 only on success. Commands
that delete something ask first, unless `--yes` is given.

## Python

```python
import matrix as mx

arm = mx.open("arm.matrix")
arm["biceps"].activation = 0.6

run = arm.studies["flex"].run(cores=16)
print(run["biceps"].stress.max())
```

Values carry units. The same functions work in the console inside the desktop application,
in a script, and on a cluster. A user can copy any GUI action as Python.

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

## Compared with other tools

| Tool | Works well | Falls short | What we do |
|---|---|---|---|
| Blender | Whole program scriptable in Python; runs without a window | Binary project files are hard to compare | Same Python reach, text project files |
| ANSYS Workbench | Clear study status; journals record actions | Files are meant to be managed only through the program | Open folder, readable by hand |
| Unreal Engine | Strong plugins and command-line tools | Large binary assets need special version control | Text settings, large files kept apart |
| DaVinci Resolve | Clear pages | Projects kept in a database by default | Pages, with ordinary folders |
| ParaView | Records actions as Python | No project or physics set-up | We add both |

## Designs

```{spec} Command line and Python equal the GUI
:id: DES-CLI-001
:status: proposed
:links: REQ-START-001, REQ-OUT-001

A test compares the list of commands in the core with those reachable from each
interface, and fails if one is missing.
```
