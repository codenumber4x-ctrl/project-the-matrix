# Read this first

The whole idea in about five minutes. The rest of the manual is reference, for when you need
the details of one part.

## The idea

The Matrix is a desktop program that simulates robots and the places they are in. It computes
how bodies bend, touch, heat up, sound, and look. It is not real time, so it can be exact
rather than quick.

The first robot has a human-like body and human-like muscles, because published human
measurements exist to check it against.

![World page of the mockup: an arm in an office, what its eye sees, and the stress in its muscles](../design/gui/screens/world-normal-dark.webp)

*A mockup with sample data. The program itself does not exist yet.*

## What a user does

```mermaid
flowchart LR
  A[Bring in a robot and a place] --> B[Repair and mesh]
  B --> C[Choose physics and materials]
  C --> D[Add muscles, senses, and rules]
  D --> E[Run on a laptop or cluster]
  E --> F[See, hear, and compare with measurements]
```

| Step | Read | See it in the mockup |
|---|---|---|
| Bring in and mesh | [Geometry and meshing](components/geometry-and-meshing.md), [starter library](components/starter-library.md) | Build, Mesh |
| Physics | [Mechanics and muscle](components/mechanics.md), [flow and heat](components/flow-heat-particles.md), [own equations](components/equations-and-fitting.md) | Physics |
| Muscles and senses | [Devices](components/devices.md), [nerves](components/nerves.md) | Devices |
| Run | [Jobs and clusters](architecture/jobs-and-clusters.md) | Study |
| Look inside | [Results](components/visualisation.md) | Results |
| Step through a place | [World view](components/world-view.md), [sound](components/acoustics.md) | World |
| Realistic pictures | [Light and rendering](components/light-and-rendering.md) | Render |

Everything in the window can also be done with a
[script or the command line](interfaces/cli-python-config.md).

## What we build, and what we reuse

We do not write new solvers where good ones exist. FEBio, Project Chrono, Kratos, OpenFOAM,
ParaView, Mitsuba, and others do the heavy work. We build the program that joins them, checks
the input, and explains problems. See [external tools](tools/index.md).

## What is built, in order

| Deliverable | What it shows |
|---|---|
| 1 | One muscle pulls, and its force is compared with human data |
| 2 | An elbow lifts a weight |
| 3 | Skin feels touch, and nerves answer |
| 4 | The arm warms up and tires |
| 5 | The arm in a room, with sound, light, and realistic pictures |
| 6 | A whole body, on a cluster |

[First deliverable](first-deliverable.md) and [roadmap](roadmap.md) give the details.

## How we know it is right

Tests are agreed before any code is written. Each has a method, something to compare with, and
a limit. Of the [210 planned tests](testing/cases/index.md), 68 belong to the first deliverable
and are approved.

## Where we are

Planning. No product code exists. The [status page](STATUS.md) shows what is done.

## What the project owner decides next

1. The [first muscle](decisions/0019-gracilis-first.md), and its
   [human data](references/muscle-data.md).
2. The nine [proposed decisions](decisions/index.md).
3. Five questions in the [user journey](requirements/user-journey.md).

## Finding your way

| You want | Go to |
|---|---|
| One word or subject | The search box |
| Every subject and its page | [Master plan](PLAN.md) |
| A screen for a requirement | [Mockup map](interfaces/mockup-map.md) |
| Why something was chosen | [Decisions](decisions/index.md) |
| Requirements with missing designs or tests | [Traceability](traceability.md) |

The feature lists of FEBio and ParaView, and the tool checks, are only for looking things up.
