# 0023. Adapter files and the program runner in C++

**Status:** proposed. A suggested change to the plan. The files below exist, and wait for approval.

**Problem:** The code design listed Python files for parts of the program itself. The owner asked for
C++ as the program and Python as the scripting language.

**Options:** Python, as listed; C++.

**Choice:** C++ for these files. The functions of this first version differ from the planned ones, as
listed below.

| Part | The plan listed | Now |
|---|---|---|
| FEBio adapter, writing | `febio/write_feb.py` | `febio/write_feb.cpp` |
| FEBio adapter, running and reading | `febio/run.cpp`, `febio/read_xplt.py` | `febio/run.cpp` |
| Program runner | `process.py` | `process/process.cpp` |

| Planned function | Now |
|---|---|
| `process.start_process`, `read_output`, `end_process` | `run_program`: one call that starts, waits, limits the time, and writes the messages to a file. `end_programs` ends all of them |
| `registry.find_environment` | `find_tool`: looks in `MATRIX_TOOLS`, or in `.tools` of the project |
| `febio.write_feb(step) -> Path` | `write_feb(model) -> text`. It takes our own record of mesh, material, movements, and loads |
| `febio.add_muscle` | Part of `write_feb`. Activation and length count, speed does not yet |
| `febio.read_xplt` | `solve`: writes, runs FEBio, and reads its text logs |
| `febio.step_library` | Not there yet. It is needed for coupling |

The planned functions come when something needs them: progress for the window, and single steps for
coupling. At first, results are read from FEBio's text logs. Its `.xplt` file comes later. The command line
stays Python with Typer, as planned.

**Reason:** It follows the owner's words, and [decision 0010](0010-languages.md): C++ for the core and
heavy work.

**Cost:** Changing how an input file is written needs a new build. Until `.xplt` is read, only the
values we ask FEBio to log are available.
