# Architecture by the arc42 topics

[arc42](https://arc42.org/overview) is a common list of twelve subjects that describe a
system. This page shows where each is covered, so nothing is forgotten.

| No. | Topic | Covered in | State |
|---|---|---|---|
| 1 | Goals | [Master plan](../PLAN.md), [user journey](../requirements/user-journey.md), [quality goals](quality-goals.md) | Written |
| 2 | Limits we must accept | [Below](#limits-we-must-accept) | Written |
| 3 | Surroundings | [System map](system-map.md), picture 1; [tools](../tools/index.md); [file formats](file-formats.md) | Written |
| 4 | Main approach | [Below](#main-approach); [decisions](../decisions/index.md) | Written |
| 5 | Building blocks | [System map](system-map.md), pictures 2 to 5; [every module and function](../modules/index.md); [architecture](overview.md); pages under "Parts we build" | Written |
| 6 | What happens when it runs | [Program flow](program-flow.md), [flows](flows.md); system map, flows 1 to 14 | Written |
| 7 | Where it runs | [Where each part runs](where-it-runs.md), [Slurm and GPU](slurm-and-gpu.md) | Written |
| 8 | Ideas used everywhere | [Below](#ideas-used-everywhere); [data records](../modules/data.md), [errors](../modules/errors.md) | Written |
| 9 | Decisions | [Decisions](../decisions/index.md) | 19 accepted, 2 proposed, 1 tentative, 1 rejected |
| 10 | Quality | [Quality goals](quality-goals.md), [tests](../testing/test-plan.md) | Written |
| 11 | Risks | [Roadmap](../roadmap.md) | Written |
| 12 | Glossary | [Glossary](../glossary.md) | Written |

## Limits we must accept

| Limit | Comes from |
|---|---|
| Native desktop program, no browser | Project owner |
| Full flexible FEA, no MuJoCo-style models | Project owner |
| Published human data only, nothing from private work | Project owner |
| Linux first, Windows through WSL2 | [Decision 0013](../decisions/0013-linux-first.md) |
| Open source, licence still tentative | [Decision 0001](../decisions/0001-open-source-licence.md) |
| GPL tools stay in separate programs and packages | [Build and release](../build/build-and-release.md) |
| Z-Anatomy and its copies stay outside our code | Its licence, CC BY-SA 4.0 |

## Main approach

Use good existing tools, and build what joins them. One project, one command layer, and one
adapter form for all tools. Each tool runs as its own program. The robot's senses, body, and
surroundings are stepped together by our engine.

## Ideas used everywhere

| Idea | Rule | Page |
|---|---|---|
| Units | Every value has one. SI inside | [Architecture](overview.md) |
| Commands and undo | Every change is a recorded command | [Architecture](overview.md) |
| All functions reachable | Window, command line, Python | [Controlling every tool](../components/tool-control.md) |
| Names | Established words first | [Names](../interfaces/naming.md) |
| Errors | What happened, where, likely cause, next step | [Program flow](program-flow.md) |
| Origin of results | Settings, versions, seeds saved | [Files](data-and-files.md) |
| Security | Unknown code never runs unasked | [Security](security.md) |
| Private items | Marked, and left out of exports | [Adapters and plugins](../components/adapters-and-plugins.md) |
