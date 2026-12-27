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

*A mockup with sample data. The window itself does not exist yet.*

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

We start with the whole [Z-Anatomy](https://github.com/Z-Anatomy/Models-of-human-anatomy) body, not
with one muscle.

| Step | What it shows |
|---|---|
| 1 | Any bone or muscle goes from file to mesh to a solved result |
| 2 | The whole body is loaded and meshed |
| 3 | Muscles move bones |
| 4 | Heat, touch, and surroundings: skin, nerves, sound, light, and realistic pictures |

A laptop does all parts one by one, or the whole body simplified with one region in detail. The
whole body in full detail needs a cluster.

[First deliverable](first-deliverable.md) and [roadmap](roadmap.md) give the details.

## How we know it is right

Tests are agreed before the part they check is built. Each has a method, something to compare with,
and a limit. Of the [245 planned tests](testing/cases/index.md), the first 68 are approved. A limit
is never loosened to make a test pass.

## Where we are

The owner approved the plan on 27 December 2026, and code has begun with the core, the meshing, and
the FEBio connection. There is no window yet. The [status page](STATUS.md) shows what is done.

## What the project owner decides next

1. Two suggested plan changes: [BodyParts3D for tests](decisions/0021-bodyparts3d-for-tests.md), and
   [adapter files in C++](decisions/0023-adapter-files-in-cpp.md).
2. The new wording of the [first deliverable](first-deliverable.md).
3. Whose [measurements](references/muscle-data.md) judge the muscle model.
4. Five questions in the [user journey](requirements/user-journey.md).

## Finding your way

| You want | Go to |
|---|---|
| One word or subject | The search box |
| Every subject and its page | [Master plan](PLAN.md) |
| A screen for a requirement | [Mockup map](interfaces/mockup-map.md) |
| Why something was chosen | [Decisions](decisions/index.md) |
| Requirements with missing designs or tests | [Traceability](traceability.md) |

The feature lists of FEBio and ParaView, and the tool checks, are only for looking things up.
