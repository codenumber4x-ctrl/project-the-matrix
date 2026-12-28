# Status

**Now:** stage 3, foundation, has begun. The trials of stage 2 are partly pending. **Last updated:** 28
December 2026.

The owner approved the plan as a starting point on 27 December 2026 and asked to begin with the
[whole Z-Anatomy body](decisions/0020-whole-body-first.md). One bone or muscle now goes the whole way: new
project, import, check, mesh, study, run, result, export, undo, redo, and open again. A test does this with a
real bone. No part is finished.

The automatic checks on GitHub pass. Results of runs, with a script that loads them, are in a private
[dataset](https://huggingface.co/datasets/Numberfour/matrix-simulation-results).

## Progress

Green is done, yellow is in progress, and grey is not started.

```mermaid
flowchart TD
  S0["0 Requirements<br/>approved, five questions open"]:::now
  S1["1 Design<br/>approved as a starting point"]:::now
  S2["2 Trials: 1 of 13 finished,<br/>T2 partly answered"]:::now
  S3["3 Foundation<br/>begun"]:::now
  S4["4 Geometry and mesh<br/>first code"]:::now
  S5["5 First physics: tissue<br/>first code"]:::now
  S6["6 Body and devices"]:::todo
  S7["7 Environment"]:::todo
  S8["8 Coupling and cluster"]:::todo
  S9["9 Release"]:::todo
  S0 --> S1 --> S2 --> S3 --> S4 --> S5
  S5 --> S6 --> S8
  S5 --> S7 --> S8 --> S9
  classDef done fill:#b7e4c7,stroke:#2d6a4f,color:#000
  classDef now fill:#ffe8a3,stroke:#946c00,color:#000
  classDef todo fill:#e5e7eb,stroke:#6b7280,color:#000
```

## Iterations so far

```mermaid
flowchart TD
  A["1 Project notes"]:::done --> B["2 Plan and folders"]:::done
  B --> C["3 Requirements and planning tools"]:::done
  C --> D["4 Full first draft"]:::done
  D --> E["5 Deeper designs, formats, links, status"]:::done
  E --> F["6 Human first, program flow,<br/>compiler, feature lists, GUI mockup"]:::done
  F --> G["7 Tests agreed first, tool checks,<br/>nerves, complete mockup"]:::done
  G --> H["8 Plan approved,<br/>first code"]:::now
  H --> I["9 Trials and<br/>deeper designs"]:::todo
  classDef done fill:#b7e4c7,stroke:#2d6a4f,color:#000
  classDef now fill:#ffe8a3,stroke:#946c00,color:#000
  classDef todo fill:#e5e7eb,stroke:#6b7280,color:#000
```

| No. | What was achieved | Commits |
|---|---|---|
| 1 | Purpose, customer, muscle and Z-Anatomy reasons, confidentiality | `987bfaf`, `321a795`, `85ae07b` |
| 2 | Coverage list, folder structure, first plan | `cac0ab4` |
| 3 | User journey with 38 requirements; planning tools chosen and tested | `46cc86f` |
| 4 | Architecture, designs for every part, 30 tool pages, 15 decisions, tests, build, roadmap | `dd8e9b8` |
| 5 | Full designs for Slurm and GPU, OpenUSD, sound, and rendering. New pages for materials, security, file formats, links, and status | `11aa313` |
| 6 | Human-like body and muscles only for now. First deliverable defined. Whole program flow in charts and a stepped map. C++20 and compiler tried on a real window. Every FEBio and ParaView feature listed. First GUI mockup | `e6e2c28` |
| 7 | [291 planned tests](testing/cases/index.md) with limits, and the first 68 to agree on. Small runs of every tool, in [tool checks](tool-checks/index.md). Touch and motor nerves added. [Complete mockup](interfaces/mockup-map.md): every page in every state, solver settings, settings files, clusters, errors, settings, and help. [Command line](interfaces/cli-python-config.md) extended with recorded scripts and a command for each task. Mockup results replaced with [small real 3D runs](tool-checks/small-3d-runs.md). [World view](components/world-view.md) added: the robot steps through a room or street and reacts to what it senses. [Starter library](components/starter-library.md) and a [realism test](components/light-and-rendering.md) against photographs added. [System map](architecture/system-map.md) redrawn down to single functions, [arc42](architecture/arc42.md) overview, [whole environments](components/importing.md) from common formats, and [every function of every tool](components/tool-control.md) in window, command line, and Python. [Code design](modules/index.md) down to each function, and [no lock-in](components/importing.md): any step alone, back at any time, every item exported. [Menus and settings compared](interfaces/compared-menus.md) with other programs, and 31 missing items added | `1f5a7e0` to `937258f` |
| 8 | Plan approved as a starting point. [Whole body first](decisions/0020-whole-body-first.md), [dependencies used as they are](decisions/0022-dependencies-unchanged.md). First C++ for units, files, reading and checking surfaces, mesh quality, and starting programs, with adapters for fTetWild and FEBio. A study file goes from a real shape to a result with one command, in the command line or Python, with two examples in `examples/`. Scripts build both tools and fetch real shapes | `fcf83a9` to `051430b` |
| 9 | The first parts joined into one program. Projects with 59 commands, history, undo, and safe saving. A first window for shapes, meshes, studies, and results, with ParaView inside. An engine in C++, which needs no Python, goes on when the window closes, and queues runs. Results are saved at chosen times. Files: STEP, IGES, BREP, STL, OBJ, PLY, VTK, Gmsh, Abaqus, and Nastran, with repair. Every function of FEBio, fTetWild, and ParaView can be searched, and most can be used. Better elements, muscle that keeps its volume, and results over time. Tests for full disks, damaged files, and stopped runs | This update |

## What each part has

| Part | Requirements | Design | Mockup | Trial | Code | Tests |
|---|---|---|---|---|---|---|
| Project files and commands | Written | Written | Not needed | None planned | Begun: 68 of 109 commands | Begun |
| Desktop GUI | Written | Written | Yes | T1, T9 | Begun: Build, Mesh, Physics, Study, Results | Begun |
| Command line and Python | Written | Written | Not needed | None planned | Begun: every command that has code, also as Python objects | Begun |
| Geometry and meshing | Written | Written | Yes | T3 | Begun: repair, fTetWild, fibres | Begun |
| Importing | Written | Written | Yes | T11 | Begun: shapes and meshes. No scenes or robots | Begun |
| Tool functions | Written | Written | Yes | T2 | Begun: search, settings, call, raw files | Begun |
| Scenes | Written | Detailed | Yes | T11 | No | Planned |
| Mechanics, muscle, contact | Written | Written | Yes | T3, T4, T5 | Begun: FEBio, several parts, steps, curves, contact | Begun |
| Flow, heat, particles | Written | Written | Yes | T7 | No | Planned |
| Sound | Written | Detailed | Yes | T8 | No | Planned |
| Light and rendering | Written | Detailed | Yes | T11, T13 | No | Planned |
| Sensors, actuators, controllers | Written | Written | Yes | None planned | Begun: activation and fatigue of a muscle, not joined to a study | Begun |
| Nerves and computation | Written | Written | Yes | None planned | No | Planned |
| Custom equations and fitting | Written | Written | Yes | None planned | No | Planned |
| Materials, fatigue, wear | Written | Written | Yes | None planned | Begun: values with source and valid range | Begun |
| Starter library | Written | Written | Yes | None planned | No | Planned |
| World view | Written | Detailed | Yes | T12 | No | Planned |
| Results | Written | Written | Yes | T1 | Begun: values, pictures, tables, plots, comparison | Begun |
| Adapters and plugins | Written | Written | Yes | T2 | Begun: fTetWild, FEBio, ParaView, Open CASCADE. One interface each for solvers and meshers. No plugins | Begun |
| Slurm and GPU | Written | Detailed | Yes | T10 | No | Planned |
| Coupling | Written | Written | Yes | T6, T7 | No | Planned |
| Security | Written | Written | Yes | None planned | Begun: limits for files, no network use | Begun |
| Build and release | None yet | Written | Not needed | T10 | Begun: developer build, also of the window | Begun |

"Detailed" has equations or file examples, settings, limits, failures, and tests. "Written"
still needs to reach that depth. "Begun" means that code or tests exist, not that they are finished.

## What does not work yet

- **Pictures:** one picture of the parts of a project works in the window, on the command line, and in Python, with
  Mitsuba 3. Pictures of a run, films, less noise, and the list of all its settings in forms are still to come.
- **Flow:** only a plain channel was run, with one condition of each kind. Real parts in the flow, heat, whirls,
  several cores, and import of cases have code or a plan, but no test
- On the command line, `matrix revert` finds nothing to take back, because each command saves. Use `matrix undo`.
- Stop in the Python panel ends loops and waiting commands, but not a single long call, such as `time.sleep(1000)`.
- `computing.cores` counts only for a study that says no number, and only when the user has set it. Else such a study
  runs on one core, so that it can be repeated.
- A parameter of the project, such as `hand_load`, cannot be used in a study file yet. Only commands understand it.
- A mesh that is too far from its shape is refused: more than 5 % of the volume, or a skin that moved more than ten
  times the allowed distance and more than one element. Of the 899 stored meshes, 22 are beyond the limits: all 20
  damaged ones, and 2 of the 163 that changed somewhat. All 716 good ones are kept.
- A stopped run can go on with the command `ResumeRun`, only when its study has `save:` under the step. A study with
  a list of parts cannot go on after a stop. Its finished moments stay in its folder.
- A new solver needs a class in `adapters/` and one line in `adapters/register.cpp`. The interfaces for
  renderers, sound methods, and equations are not written yet.
- A study with a list of parts takes no fibres or activation, no joints, and no ten-point elements yet. Studies with
  one part still do the muscles.
- Its forms offer every feature of the solver only by name, with its settings typed as a table. A list to choose from,
  with a field for each setting, comes next. In FEBio, only solids were run so far, not fluid or biphasic models.
- Sliding contact was run on one pair of bones only, 40 times on new meshes. It has no comparison with a known
  answer yet.
- Model files of FEBio cannot be imported into a study or exported from one yet.
- In the 3D view, faces are picked one by one, up to an edge, or as a side. A brush, points, and volumes are only
  reached with rules.
- The pages Devices, World, and Render only say what comes later.
- The window was tried without a graphics card only, and not on WSL2.
- Volume muscles do not react to speed. FEBio's own setting for it does nothing, see the
  [tool check](tool-checks/febio.md).
- The mesher makes another mesh each time. In one of six runs, the skin of the long head of the biceps moved
  1.10 mm where 1 mm is allowed, so the test of the stored body cases can fail now and then.

## Numbers

| Item | Count |
|---|---|
| Requirements | 62 approved |
| Designs | 97 approved, 1 proposed: the new wording of `DES-PLAN-001` |
| Planned tests | 291 in 39 groups. The first 68 are approved: 27 have code, and 20 more have code for a part. `python3 tests/check_ids.py` lists them |
| Decisions | 26 accepted, 1 tentative, 1 rejected |
| Tools documented | 31 |
| File formats documented | 43 |
| FEBio features listed | 1,429, with 3,011 settings |
| ParaView features listed | 242 sources, 277 filters |
| Gmsh features listed | 370 functions, 719 settings |
| Mitsuba features listed | 104 parts |
| Code design | 11 programs and libraries, 101 modules, 467 functions, 93 data records, 105 commands, 35 errors |
| System map | 137 views, with every module, function, and call; 36 tools; 14 flows |
| Mockup | 61 page views and 149 windows, in two themes, with the functions behind each |

Every requirement has a design, and every design has a planned test. The
[traceability page](traceability.md) lists any gap.

## Next

**The work,** as [issues in four steps](https://github.com/codenumber4x-ctrl/project-the-matrix/milestones):

1. Any part of the body from file to mesh to FEBio, with its tests. Works in window, command line, and Python; 21 approved tests still
   have no code.
2. The whole body loaded and meshed. First run: 879 of 957 parts have a mesh close to the shape. The thin sheets
   fail. All are [stored as test cases](testing/test-plan.md).
3. Muscles move bones, with Project Chrono.
4. Heat, touch, and surroundings.
5. Beside these: trials T3 and T5. Bring the remaining
   "Written" designs to "Detailed", starting with meshing, mechanics, and flow.

**The owner decides:**

1. The new wording of the [first deliverable](first-deliverable.md).
2. The papers and raw data still missing for the gracilis, listed in [muscle
   data](references/muscle-data.md). Its measurements judge the muscle model, and nothing more.
3. The open questions in the [user journey](requirements/user-journey.md).

## Keeping this page honest

Update it in the same commit as the work. A part is marked done only when its test has
passed. From stage 3, the counts are produced automatically from the linked IDs.
