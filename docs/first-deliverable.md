# What the software must do, and what comes first

## What the finished platform does

A person describes a robot and its surroundings, chooses the physics, and gets back
movement, forces, heat, sound, and images that can be compared with real measurements.

| Step | The person gives | The platform returns | How we know it is right |
|---|---|---|---|
| Build | CAD, scans, robot or scene files | One project with parts, joints, materials, and units | Volume and mass match the original |
| Repair | Faulty surfaces | Closed surfaces and a list of every change | Change in shape stays below a set limit |
| Mesh | Wanted detail | Meshes for each kind of physics | No inverted elements; answers settle as the mesh gets finer |
| Physics | Physics, loads, contacts, own equations | A complete study, with missing facts listed | Units agree; every solver feature can be reached |
| Devices | Sensors, muscles, commands | Signals and forces | Each stage matches a known circuit or equation |
| Run | Laptop or cluster | Progress, saved points, clear failures | Same answer on both, within set limits |
| Results | Questions | Fields, plots, sound, images, reports | Values read back equal the solver's |
| Fit | Measurements | Parameter values with likely ranges | Known values are found again from test data |

The [user journey](requirements/user-journey.md) lists all requirements, and the
[program flow](architecture/program-flow.md) shows how these steps connect.

## First deliverable: the whole body, step by step

**In one sentence:** open the program, load the Z-Anatomy body, take any part of it from file to
mesh to solved result, then let its muscles move its bones.

**Why this one:** the owner wants the whole body as the starting point, not one muscle. See
[decision 0020](decisions/0020-whole-body-first.md). All parts take one path: file, mesh, solve,
compare. We use Z-Anatomy or the original it came from, and never our own 3D shapes.

| Step | What works at the end | Main tools added |
|---|---|---|
| 1 | Any bone or muscle, from file to mesh to FEBio | fTetWild, FEBio |
| 2 | The whole body loaded and meshed | None |
| 3 | Muscles move bones | Project Chrono |
| 4 | Heat, touch, and surroundings | Those of deliverables 3 to 5 below |

**Honest limit:** a detailed solid model of the whole body at once needs a cluster. A laptop does all
parts one by one, or the whole body simplified with one region in detail.

### What a user can do with it

1. Start the program and open the Z-Anatomy body, or any part of it.
2. See bones and muscles in 3D, with fibre directions.
3. Create a mesh of each part and see its quality.
4. Choose a material with sources, and set an activation curve.
5. Run a test, watch progress, and cancel if needed.
6. See stress and movement in 3D, and force plotted over time.
7. Compare with a published curve, see the error, and save a report.
8. Do all of it again from the command line and from Python, and get the same numbers.

### The tests it must pass

The muscle tests stay approved, with their limits. They judge the muscle model that every muscle of
the body uses.

| Test | What is done | Compared with | Pass limit |
|---|---|---|---|
| Passive stretch | Pull the resting muscle | Published stress-stretch curve | Inside the published spread |
| Fixed length | Activate at several lengths | Published force-length curve | Peak within 10%, best length within 5% |
| Fixed load | Lift different weights | Published force-speed curve | Within 10% from 0 to 60% of top speed |
| Twitch | One short activation | Published rise and fall times | Within 15% |
| Fatigue | Hold a level until force drops | Published endurance times | Inside the published spread |
| Finer mesh | Halve the element size | Our own coarser answer | Force changes by less than 2% |
| Known answer | Simple stretch of a real bone | Exact equation | Within 0.1% |
| Three interfaces | Window, command line, Python | Each other | Identical input files and results |

The [muscle tests](testing/cases/muscle.md) give the method for each. The full first set has
[68 tests](testing/cases/index.md), including saving, meshes, errors, and the window.

The limits are approved and fixed. Published data is split: one part sets the material, and
another part judges it. Which muscle's measurements judge the model is still open. The published
measurements we have are for the [gracilis](references/muscle-data.md).

### Included and left out

| Included | Left out until later |
|---|---|
| Linux and WSL2 on one computer | GPU. A cluster, needed only for the whole body in full detail |
| Every bone and muscle of Z-Anatomy, one by one, then together | Skin, until step 4 |
| FEBio, one mesher, ParaView view. Chrono from step 3 | All other solvers, until step 4 |
| Build, Mesh, Physics, Study, Results pages | Devices and Render pages, shown as "later" |
| Raw FEBio file and full feature list | Guided forms for every feature |
| Import of surfaces, with a list of their faults | Repair of badly broken surfaces |

### Tools it needs

FEBio 4.13, fTetWild, ParaView 6.2.1, Qt 6.12.1, Open CASCADE 8.0, HDF5, and Pixi. This is the core
plus one solver, so it also proves the installer. Project Chrono joins in step 3.

## The deliverables as the tests count them

The planned tests are marked D1 to D6 from the earlier order, which began with one muscle. The marks
stay, so that each test keeps its place. The closest match is: step 1 with D1, step 3 with D2, and
step 4 with D3 to D5. D6 is the whole body moving with one detailed region, on a cluster.

Each one adds one main thing and keeps all earlier tests passing. Studies E1 to E8 are in the
[test plan](testing/test-plan.md).

```mermaid
flowchart LR
  D1["1 One muscle<br/>FEBio, GUI, comparison"] --> D2["2 Elbow lifts a weight<br/>bones, joint, several muscles"]
  D2 --> D3["3 Skin and touch<br/>contact, sensors, circuits"]
  D3 --> D4["4 Warm, tired arm<br/>heat, fatigue, coupling"]
  D4 --> D5["5 Arm in a room<br/>air, sound, light"]
  D5 --> D6["6 Whole body<br/>mixed detail, cluster"]
```

| No. | Result a user sees | Main tools added | Test study |
|---|---|---|---|
| 1 | Force of one muscle beside human data | FEBio, ParaView | One muscle |
| 2 | Elbow angle and joint force while lifting | Project Chrono, preCICE, Z-Anatomy arm | E2 |
| 3 | Pressure, voltage, and touch nerve spikes, and a grip that reacts to them | SUNDIALS, contact, TouchSim | E1, without heat, and E8 |
| 4 | Temperature and loss of force over time | FEniCSx | E1, with heat |
| 5 | What the robot hears and sees | OpenFOAM, PFFDTD, Pyroomacoustics, Mitsuba 3 | E3, E4, E5 |
| 6 | Whole-body movement with one detailed region | Slurm, Apptainer, MOOSE or Kratos | E1 and E6 on a cluster |

No date is given until the trials in the [roadmap](roadmap.md) show how hard each part is.

## Designs

This wording is new, so it waits for the owner's approval.

```{spec} First deliverable: the whole body, step by step
:id: DES-PLAN-001
:status: proposed
:links: REQ-START-001, REQ-FIT-001

Any part of the Z-Anatomy body goes through the whole platform, from file to mesh to solved result
and comparison, in all three interfaces. Then the whole body does, then muscles move bones, and then
heat, touch, and surroundings are added.
```
