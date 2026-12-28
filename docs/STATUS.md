# Status

**Now:** stage 3, foundation, has begun. The trials of stage 2 are partly pending. **Last updated:** 28
December 2026.

The owner approved the plan as a starting point on 27 December 2026 and asked to begin with the
[whole Z-Anatomy body](decisions/0020-whole-body-first.md). The first code exists. No part is
finished.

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
| 7 | [245 planned tests](testing/cases/index.md) with limits, and the first 68 to agree on. Small runs of every tool, in [tool checks](tool-checks/index.md). Touch and motor nerves added. [Complete mockup](interfaces/mockup-map.md): every page in every state, solver settings, settings files, clusters, errors, settings, and help. [Command line](interfaces/cli-python-config.md) extended with recorded scripts and a command for each task. Mockup results replaced with [small real 3D runs](tool-checks/small-3d-runs.md). [World view](components/world-view.md) added: the robot steps through a room or street and reacts to what it senses. [Starter library](components/starter-library.md) and a [realism test](components/light-and-rendering.md) against photographs added. [System map](architecture/system-map.md) redrawn down to single functions, [arc42](architecture/arc42.md) overview, [whole environments](components/importing.md) from common formats, and [every function of every tool](components/tool-control.md) in window, command line, and Python. [Code design](modules/index.md) down to each function, and [no lock-in](components/importing.md): any step alone, back at any time, every item exported. [Menus and settings compared](interfaces/compared-menus.md) with other programs, and 31 missing items added | `1f5a7e0` to `937258f` |
| 8 | Plan approved as a starting point. [Whole body first](decisions/0020-whole-body-first.md), [dependencies used as they are](decisions/0022-dependencies-unchanged.md). First C++ for units, files, reading and checking surfaces, mesh quality, and starting programs, with adapters for fTetWild and FEBio. A study file goes from a real shape to a result with one command, in the command line or Python, with two examples in `examples/`. Scripts build both tools and fetch real shapes | This update |

## What each part has

| Part | Requirements | Design | Mockup | Trial | Code | Tests |
|---|---|---|---|---|---|---|
| Project files and commands | Written | Written | Not needed | None planned | Begun: units, safe saving | Planned |
| Desktop GUI | Written | Written | Yes | T1, T9 | No | Planned |
| Command line and Python | Written | Written | Not needed | None planned | Begun: `check`, `mesh`, `run`, `doctor` | Planned |
| Geometry and meshing | Written | Written | Yes | T3 | Begun | Planned |
| Importing | Written | Written | Yes | T11 | Begun: STL and OBJ | Planned |
| Tool functions | Written | Written | Yes | T2 | No | Planned |
| Scenes | Written | Detailed | Yes | T11 | No | Planned |
| Mechanics, muscle, contact | Written | Written | Yes | T3, T4, T5 | Begun: FEBio, one part | Planned |
| Flow, heat, particles | Written | Written | Yes | T7 | No | Planned |
| Sound | Written | Detailed | Yes | T8 | No | Planned |
| Light and rendering | Written | Detailed | Yes | T11, T13 | No | Planned |
| Sensors, actuators, controllers | Written | Written | Yes | None planned | No | Planned |
| Nerves and computation | Written | Written | Yes | None planned | No | Planned |
| Custom equations and fitting | Written | Written | Yes | None planned | No | Planned |
| Materials, fatigue, wear | Written | Written | Yes | None planned | No | Planned |
| Starter library | Written | Written | Yes | None planned | No | Planned |
| World view | Written | Detailed | Yes | T12 | No | Planned |
| Results | Written | Written | Yes | T1 | Begun: `.vtu` file and summary | Planned |
| Adapters and plugins | Written | Written | Yes | T2 | Begun: fTetWild, FEBio | Planned |
| Slurm and GPU | Written | Detailed | Yes | T10 | No | Planned |
| Coupling | Written | Written | Yes | T6, T7 | No | Planned |
| Security | Written | Written | Yes | None planned | No | Planned |
| Build and release | None yet | Written | Not needed | T10 | Begun: developer build | Planned |

"Detailed" has equations or file examples, settings, limits, failures, and tests. "Written"
still needs to reach that depth. "Begun" means that code exists, not that it is finished or that its
tests have passed.

## Numbers

| Item | Count |
|---|---|
| Requirements | 62 approved |
| Designs | 97 approved, 1 proposed: the new wording of `DES-PLAN-001` |
| Planned tests | 245 in 39 groups. The first 68 are approved. Code for them is being written. `python3 tests/check_ids.py` counts those that have it |
| Decisions | 24 accepted, 1 tentative, 1 rejected |
| Tools documented | 31 |
| File formats documented | 43 |
| FEBio features listed | 1,429, with 3,011 settings |
| ParaView features listed | 242 sources, 277 filters |
| Gmsh features listed | 370 functions, 719 settings |
| Mitsuba features listed | 104 parts |
| Code design | 11 programs and libraries, 101 modules, 454 functions, 93 data records, 99 commands, 35 errors |
| System map | 137 views, with every module, function, and call; 36 tools; 14 flows |
| Mockup | 61 page views and 149 windows, in two themes, with the functions behind each |

Every requirement has a design, and every design has a planned test. The
[traceability page](traceability.md) lists any gap.

## Next

**The work,** as [issues in four steps](https://github.com/codenumber4x-ctrl/project-the-matrix/milestones):

1. Any part of the body from file to mesh to FEBio, with its tests.
2. The whole body loaded and meshed. First run: 879 of 957 parts have a mesh close to the shape. The thin sheets
   fail. All are [stored as test cases](testing/test-plan.md).
3. Muscles move bones, with Project Chrono.
4. Heat, touch, and surroundings.
   Hearing has begun: the [ear shapes](references/ear-shapes.md) are measured and meshed, and one study presses on the
   eardrum. The cochlea of the atlas has less than one true turn, and the platform still lacks vibration,
   joined parts, and better elements for thin sheets.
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
