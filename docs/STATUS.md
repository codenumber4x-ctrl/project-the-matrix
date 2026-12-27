# Status

**Now:** stage 1, design. **Last updated:** 27 December 2026.

No product code exists, by decision. The designs are written and wait for approval.

## Progress

Green is done, yellow is in progress or waiting for approval, and grey is not started.

```mermaid
flowchart TD
  S0["0 Requirements<br/>written, waiting for approval"]:::now
  S1["1 Design<br/>documents and first mockup written"]:::now
  S2["2 Trials: 0 of 13"]:::todo
  S3["3 Foundation"]:::todo
  S4["4 Geometry and mesh"]:::todo
  S5["5 First physics: tissue"]:::todo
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
  F --> G["7 Tests agreed first, tool checks,<br/>nerves, complete mockup"]:::now
  G --> H["8 Deeper designs"]:::todo
  H --> I["9 Trials"]:::todo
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
| 6 | Human-like body and muscles only for now. First deliverable defined. Whole program flow in charts and a stepped map. C++20 and compiler tried on a real window. Every FEBio and ParaView feature listed. First GUI mockup | This update |
| 7 | [245 planned tests](testing/cases/index.md) with limits, and the first 68 to agree on. Small runs of every tool, in [tool checks](tool-checks/index.md). Touch and motor nerves added. [Complete mockup](interfaces/mockup-map.md): every page in every state, solver settings, settings files, clusters, errors, settings, and help. [Command line](interfaces/cli-python-config.md) extended with recorded scripts and a command for each task. Mockup results replaced with [small real 3D runs](tool-checks/small-3d-runs.md). [World view](components/world-view.md) added: the robot steps through a room or street and reacts to what it senses. [Starter library](components/starter-library.md) and a [realism test](components/light-and-rendering.md) against photographs added. [System map](architecture/system-map.md) redrawn down to single functions, [arc42](architecture/arc42.md) overview, [whole environments](components/importing.md) from common formats, and [every function of every tool](components/tool-control.md) in window, command line, and Python. [Code design](modules/index.md) down to each function, and [no lock-in](components/importing.md): any step alone, back at any time, every item exported. [Menus and settings compared](interfaces/compared-menus.md) with other programs, and 31 missing items added | `1f5a7e0`, this update |

## What each part has

| Part | Requirements | Design | Mockup | Trial | Code | Tests |
|---|---|---|---|---|---|---|
| Project files and commands | Written | Written | Not needed | None planned | No | Planned |
| Desktop GUI | Written | Written | Yes | T1, T9 | No | Planned |
| Command line and Python | Written | Written | Not needed | None planned | No | Planned |
| Geometry and meshing | Written | Written | Yes | T3 | No | Planned |
| Importing | Written | Written | Yes | T11 | No | Planned |
| Tool functions | Written | Written | Yes | T2 | No | Planned |
| Scenes | Written | Detailed | Yes | T11 | No | Planned |
| Mechanics, muscle, contact | Written | Written | Yes | T3, T4, T5 | No | Planned |
| Flow, heat, particles | Written | Written | Yes | T7 | No | Planned |
| Sound | Written | Detailed | Yes | T8 | No | Planned |
| Light and rendering | Written | Detailed | Yes | T11, T13 | No | Planned |
| Sensors, actuators, controllers | Written | Written | Yes | None planned | No | Planned |
| Nerves and computation | Written | Written | Yes | None planned | No | Planned |
| Custom equations and fitting | Written | Written | Yes | None planned | No | Planned |
| Materials, fatigue, wear | Written | Written | Yes | None planned | No | Planned |
| Starter library | Written | Written | Yes | None planned | No | Planned |
| World view | Written | Detailed | Yes | T12 | No | Planned |
| Results | Written | Written | Yes | T1 | No | Planned |
| Adapters and plugins | Written | Written | Yes | T2 | No | Planned |
| Slurm and GPU | Written | Detailed | Yes | T10 | No | Planned |
| Coupling | Written | Written | Yes | T6, T7 | No | Planned |
| Security | Written | Written | Yes | None planned | No | Planned |
| Build and release | None yet | Written | Not needed | T10 | No | Planned |

"Detailed" has equations or file examples, settings, limits, failures, and tests. "Written"
still needs to reach that depth.

## Numbers

| Item | Count |
|---|---|
| Requirements | 62 proposed, 0 approved |
| Designs | 98 proposed, 0 approved |
| Planned tests | 245 in 39 groups. 68 belong to deliverable 1 and are approved. 0 written as code |
| Decisions | 9 accepted, 9 proposed, 1 tentative |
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

1. Owner reviews the [mockup](interfaces/gui.md) and the other proposed decisions, and answers
   the five questions in the [user journey](requirements/user-journey.md).
2. Owner approves or changes the [first muscle](decisions/0019-gracilis-first.md), and helps to get
   the papers and raw data listed in [muscle data](references/muscle-data.md).
3. Bring the remaining "Written" designs to "Detailed", starting with meshing, mechanics,
   and flow.
4. Run trials T1, T3, and T5.

## Keeping this page honest

Update it in the same commit as the work. A part is marked done only when its test has
passed. From stage 3, the counts are produced automatically from the linked IDs.
