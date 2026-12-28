# Test plan

This page gives the levels, tools, and groups. [277 single tests](cases/index.md) give the
method, the answer to compare with, and the limit.

## Levels

| Level | Question | When it runs |
|---|---|---|
| Unit | Does each function work? | Every push |
| Contract | Does each adapter follow the same rules? | Every pull request |
| Verification | Are the equations solved correctly? | Small ones per pull request, all nightly |
| Cross-check | Do two solvers agree? | Nightly |
| Integration | Do two parts work together? | Pull request and nightly |
| Coupling | Are force, heat, and mass conserved? | Nightly |
| GUI | Can a user complete the task? | Pull request |
| Security | Can someone else's file or plugin do harm? | Pull request and nightly |
| Performance | Has it become slower or larger? | Weekly |
| Failure | What happens when something breaks? | Weekly |
| Validation | Does it match real measurements? | Weekly and before release |
| End to end | Does a full study work? | Nightly and before release |

**Verification** checks the mathematics. **Validation** checks reality. Both are needed.

## Tools for testing

| Tool | Version | Licence | Used for |
|---|---|---|---|
| [pytest](https://docs.pytest.org/) | 9.2.0 | MIT | Python and most integration tests |
| [Catch2](https://github.com/catchorg/Catch2) | 3.16.1 | BSL-1.0 | C++ tests |
| [CTest](https://cmake.org/cmake/help/latest/manual/ctest.1.html) | With CMake 4.5 | BSD-3 | Running all C++ tests |
| [Hypothesis](https://hypothesis.readthedocs.io/) | 6.179.0 | MPL-2.0 | Random valid and invalid inputs |
| [pytest-regressions](https://pytest-regressions.readthedocs.io/) | 3.1.1 | MIT | Comparing numbers with stored results |
| [Qt Test](https://doc.qt.io/qt-6/qttest-index.html) | With Qt | LGPL-3 | Clicks and keys in the C++ window |
| [pytest-qt](https://pytest-qt.readthedocs.io/) | 4.5.0 | MIT | Python panels |
| Xvfb | System package | MIT | GUI tests without a screen |
| [ReFrame](https://reframe-hpc.readthedocs.io/) | 4.11.1 | BSD-3 | Tests and speed on Slurm clusters |
| [pytest-benchmark](https://pytest-benchmark.readthedocs.io/) | 5.3.1 | BSD-2 | Speed of our own functions |
| [Sanitizers](https://clang.llvm.org/docs/AddressSanitizer.html) | With the compiler | Apache-2.0 | Memory and thread errors in C++ |
| [gcovr](https://gcovr.com/), [coverage.py](https://coverage.readthedocs.io/) | 8.9, 7.18.1 | BSD-3, Apache-2.0 | Which lines tests reach |
| [Ruff](https://docs.astral.sh/ruff/), [mypy](https://mypy.readthedocs.io/), clang-tidy | 0.17.8, 2.5.0, 23.1 | MIT, MIT, Apache-2.0 | Style and simple errors |
| [Import Linter](https://import-linter.readthedocs.io/) | 2.18 | BSD-2 | Stops forbidden links between our parts |
| [Syft](https://github.com/anchore/syft), [REUSE](https://reuse.software/) | 1.58.0, 6.3.0 | Apache-2.0, mixed | Contents and licences of a release |

[Squish](https://www.qt.io/quality-assurance/squish) is a paid alternative for GUI tests.
We start without it.

## Reference problems

| Physics | Test | Compared with |
|---|---|---|
| Solids | Patch test, bending beam, Cook's membrane | Exact or published values |
| Contact | Hertz sphere, contact patch test, sliding block with friction | Exact values |
| Motion | Pendulum, spinning body, flexible slider-crank | Exact or published values |
| Muscle | Fixed length, fixed load, passive stretch | Published muscle data |
| Heat | Heated bar, two bars touching, radiating plates | Exact values |
| Flow | Pipe flow, lid-driven cavity, flow around a cylinder | Exact or published values |
| Air and heat | Heated square cavity | de Vahl Davis, 1983 |
| Fluid-structure | Flexible bar behind a cylinder | Turek and Hron benchmark |
| Particles | Falling sphere, particle in a bend | Exact values |
| Sound | Sound in a closed box, one reflection, edge diffraction | Exact values, BRAS data |
| Light | White furnace test, known lamp and surface, lens focus | Exact values |
| Devices | RC circuit, activation ODE | Exact values |
| Nerves | Vibration, steady tendon force, motor neuron pool | TouchSim, published formulas and worked examples |
| Hearing | Middle ear and cochlea against a second program, then against human ears | [Hearing tests](cases/hearing.md) |
| Custom PDE | Made-up exact solution on finer and finer meshes | Expected error reduction |
| Fitting | Recover known parameters from artificial noisy data | The known values |

BRAS's authors warn that measurement uncertainty prevents using its scenes as a direct
reference, so we compare within that uncertainty.

## Tests for each external tool

Every adapter must pass the same list:

1. Installs on a clean Linux and a clean WSL2 system
2. Runs one of the tool's own examples and gets its published result
3. Lists its features, and the count matches the tool's own list
4. Writes an input, runs, and reads results with correct units
5. Stops cleanly, and continues from a saved point
6. Gives a clear message for a wrong input and for a crash
7. Gives the same answer with one core and several, within tolerance
8. Passes its reference problems from the table above

## End-to-end studies

| Study | Shows |
|---|---|
| E1: Warm pipe | Hand presses a warm pipe. Pressure, heat, touch signal |
| E2: Muscle lifts a load | Command, muscle, bone, tendon, motion |
| E3: Robot hears a speaker | Room, body, two ears, playable sound |
| E4: Camera sees a scene | Light, lens, noise, image |
| E5: Dust and wind | Air, particles, deposits on skin |
| E6: Oil through a joint | Internal flow with moving walls |
| E7: Fit a material | Data, fit, uncertainty, check on unused data |
| E8: Hold and feel | Touch nerves, a user's rule, motor neurons, grip |

Before E2, step 1 of the [first deliverable](../first-deliverable.md) tests single parts. A robot
without muscles is tested later, under [decision 0016](../decisions/0016-human-first.md).

Each runs from the GUI, command line, and Python, on a laptop, and from stage 8 on a
cluster.

## Stored cases of the whole body

Each of the 959 parts of Z-Anatomy is one stored case: its shape, its settings, its mesh, and the expected values.
They are in a private [dataset](https://huggingface.co/datasets/Numberfour/z-anatomy-meshes), because anatomy is
kept out of this repository. `packaging/anatomy/fetch_body_cases.sh` downloads them and checks a fingerprint of
every file.

| Grade | Parts | Meaning |
|---|---|---|
| good | 716 | Skin moved up to 1 mm, volume changed up to 1 % |
| changed | 163 | Up to 10 mm, or up to 5 % |
| damaged | 20 | More than that. Kept, to test that such a mesh is noticed |
| failed | 58 | No mesh, with the reason. Nearly all are thin sheets |
| group | 2 | Holds other parts |

The test reads ten cases and meshes three again. `MATRIX_ALL_CASES=1` reads all of them. The cases show that the
program gives the same answer as before. They do not show that a mesh is right. The two solved
studies of `examples/` are stored in the same way, in the
[results dataset](https://huggingface.co/datasets/Numberfour/matrix-simulation-results).

## Stored cases of the ear

The 74 ear shapes are stored in the same way, but on this computer only. They are for
[non-commercial use](../decisions/0026-inner-ear-as-a-test-case.md), so nothing downloads them. `fetch_ear.sh` takes the
shapes out of Z-Anatomy, and `examples/mesh_ear.py` makes the cases. Two tests use them, and show as
"Disabled" without them. Grades and results are in [ear shapes](../references/ear-shapes.md).

## Failure tests

Full disk, too little memory, lost cluster connection, stopped job, missing tool, damaged
project, wrong GPU driver, inverted element, and a coupling that does not converge.

## When a part is finished

- Its requirements are met and linked to passing tests
- Its error is within the stated limit
- It works from the GUI, command line, and Python
- Its results can be saved, reopened, and repeated
- Its limits and licence are documented
- A second person has reviewed it

A failing test is never removed to make a build pass.

## Where tests run

GitHub's own machines run small CPU tests. GPU and Slurm tests need machines we provide.
Those must never run code from unknown contributors.

## Groups of planned tests

Each group has single tests, numbered from 101, in the [detailed pages](cases/index.md).

```{test} Same project from three interfaces
:id: TST-CORE-001
:status: planned
:links: DES-CORE-001, DES-CLI-001, DES-GUI-001

Build one project in each interface and compare the saved files.
```

```{test} Scripts and single commands
:id: TST-CORE-011
:status: planned
:links: DES-CLI-001, DES-CLI-002, DES-CLI-003, DES-CLI-004

Do a whole study without the window, from a recorded script and from single commands, with
and without a screen.
```

```{test} Interrupted save and old projects
:id: TST-CORE-002
:status: planned
:links: DES-CORE-002, DES-CORE-003, DES-CORE-004

Stop the program while saving, open an old project, and open one with a missing tool. No
data is lost, and units are unchanged.
```

```{test} Import and repair a set of damaged models
:id: TST-GEO-001
:status: planned
:links: DES-GEO-001, DES-GEO-002, DES-GEO-003

Models with known holes, overlaps, and wrong units. Every fault is found, and every change
is measured.
```

```{test} Prepare the Z-Anatomy arm
:id: TST-GEO-002
:status: planned
:links: DES-GEO-004

Bones, muscles, and skin become meshes that pass the quality gate, within the allowed
volume change.
```

```{test} Mesh quality gate
:id: TST-MESH-001
:status: planned
:links: DES-MESH-001, DES-MESH-002, DES-MESH-003, DES-GUI-003

An inverted element blocks the run. A refinement study shows the expected error reduction.
```

```{test} Mechanics reference problems
:id: TST-MECH-001
:status: planned
:links: DES-MECH-001, DES-MECH-003, DES-MECH-004, DES-MECH-005

All solid, contact, and motion problems pass, and two solvers agree on the same case.
```

```{test} Muscle against published data
:id: TST-MECH-002
:status: planned
:links: DES-MECH-002

Fixed length, fixed load, and passive stretch at several activation levels. H1 and H2 agree
within a stated limit.
```

```{test} Flow, heat, and particle problems
:id: TST-FLOW-001
:status: planned
:links: DES-FLOW-001, DES-FLOW-002, DES-FLOW-003

Reference problems pass, and heat and mass balance.
```

```{test} Sound reference problems
:id: TST-SND-001
:status: planned
:links: DES-SND-001, DES-SND-002, DES-SND-003, DES-SND-004, DES-SND-005

Closed-box, reflection, and diffraction cases pass on both sides of the joining frequency.
```

```{test} Light and camera problems
:id: TST-LGT-001
:status: planned
:links: DES-LGT-001, DES-LGT-002, DES-LGT-003, DES-LGT-004, DES-LGT-005, DES-ENV-001

Light is conserved, a lens focuses where optics predicts, and noise matches its model.
```

```{test} Devices and controller timing
:id: TST-DEV-001
:status: planned
:links: DES-DEV-001, DES-DEV-002, DES-DEV-003, DES-DEV-004

Circuits match exact answers, and a controller sees correct timing however slow the solver.
```

```{test} Custom equation and fitting
:id: TST-EQN-001
:status: planned
:links: DES-EQN-001, DES-FIT-001

A made-up solution converges as expected. Known parameters are recovered from noisy data.
```

```{test} Studies and jobs
:id: TST-RUN-001
:status: planned
:links: DES-RUN-001, DES-RUN-002, DES-RUN-003, DES-RUN-004, DES-RUN-005

Run on a laptop and on a Slurm test cluster, stop, continue, and compare. Each failure test
gives a clear message.
```

```{test} Coupling conserves
:id: TST-RUN-002
:status: planned
:links: DES-RUN-006

The Turek and Hron problem passes. Force, heat, and mass balance at each exchange.
```

```{test} Adapter contract
:id: TST-ADP-001
:status: planned
:links: DES-ADP-001, DES-ADP-002, DES-ADP-003, DES-GUI-002

Every adapter passes the eight steps above. A private plugin never appears in an export
unless chosen.
```

```{test} Robot in a realistic place
:id: TST-WLD-001
:status: planned
:links: DES-WLD-001, DES-WLD-002, DES-WLD-003, DES-WLD-004, DES-WLD-005

The robot reacts to light, sound, and touch at the right time, in a room and in a street, and
a run can be continued from any saved moment.
```

```{test} Results, comparison, and export
:id: TST-VIS-001
:status: planned
:links: DES-VIS-001, DES-VIS-002, DES-VIS-003, DES-VIS-004, DES-OUT-001

Local and remote views match. Exported files open in other programs and carry the run ID.
```

```{test} Slurm and GPU jobs
:id: TST-SLM-001
:status: planned
:links: DES-SLM-001, DES-SLM-002, DES-SLM-003, DES-SLM-004

On a small Slurm cluster in containers: every job shape runs, a job continues after its time
limit and after a node is stopped, and a wrong GPU request is refused with a reason. Repeat
on a real cluster with GPUs.
```

```{test} Starter library
:id: TST-LIB-001
:status: planned
:links: DES-LIB-001, DES-LIB-002

Every room, street, object, and material is complete, true to size, and legally shareable.
```

```{test} OpenUSD scenes
:id: TST-USD-001
:status: planned
:links: DES-USD-001, DES-USD-002, DES-USD-003

Scenes in different units and directions join correctly, survive a trip through Blender, and
the display surface follows a known deformation.
```

```{test} Materials, fatigue, and wear
:id: TST-MAT-001
:status: planned
:links: DES-MAT-001, DES-MAT-002, DES-MAT-003

Units and ranges are checked, fatigue follows published curves, and wear matches the exact
answer for a sliding block.
```

```{test} Security
:id: TST-SEC-001
:status: planned
:links: DES-SEC-001, DES-SEC-002

An untrusted project runs nothing, broken files do not crash the desktop, and no network
connection is made without a user action.
```

```{test} Accessible interface
:id: TST-GUI-001
:status: planned
:links: DES-GUI-004

Complete study E1 by keyboard at 200% size. Automatic checks cover contrast and names.
```

```{test} Established names
:id: TST-GUI-002
:status: planned
:links: DES-GUI-005

Compare every label with the agreed list.
```

```{test} Every function of every tool
:id: TST-TOOL-001
:status: planned
:links: DES-TOOL-001

Compare each list with the tool's own, and call one function in all three ways.
```

```{test} The tool's own window
:id: TST-TOOL-002
:status: planned
:links: DES-TOOL-002

Change a file in the tool's own window, and check that every change is noticed.
```

```{test} Whole environments
:id: TST-IMP-001
:status: planned
:links: DES-IMP-001

Load one room from several formats, and check sizes, looks, and the list of gaps.
```

```{test} Start anywhere, take everything out
:id: TST-OPEN-001
:status: planned
:links: DES-OPEN-001, DES-OPEN-002

Do single steps on loose files, go back after solving, and read every export with another program.
```

```{test} Everyday editing
:id: TST-EDIT-001
:status: planned
:links: DES-EDIT-001, DES-EDIT-002, DES-EDIT-003, DES-EDIT-004, DES-EDIT-005

Edit, select, place, name values, record, refresh, and find contacts, then undo.
```

```{test} View and stored results
:id: TST-VIEW-001
:status: planned
:links: DES-VIEW-001, DES-RUN-007

The view never changes the model, and fewer stored values never change the answer.
```

```{test} Settings, messages, and faults
:id: TST-SET-001
:status: planned
:links: DES-SET-001, DES-SET-002

Settings can be found, undone, and moved. Faults can be traced.
```

```{test} One muscle, from file to comparison
:id: TST-PLAN-001
:status: planned
:links: DES-PLAN-001

The eight tests of the [first deliverable](../first-deliverable.md) pass within their limits.
```

```{test} Every step happens in order
:id: TST-CORE-010
:status: planned
:links: DES-CORE-010

One study run from each interface leaves the same record of the 18 steps. Each failure in the
table on the program flow page is caused on purpose, and the stated message appears.
```

```{test} Nerves, computation, and motor neurons
:id: TST-NRV-001
:status: planned
:links: DES-NRV-001

Touch fibres answer as TouchSim and published recordings say, with stress from FEBio.
```

```{test} Hearing, from sound to nerve signals
:id: TST-HEAR-001
:status: planned
:links: DES-HEAR-001, DES-HEAR-002, DES-HEAR-003, DES-HEAR-004, DES-HEAR-005, DES-HEAR-006, DES-HEAR-007, DES-HEAR-008

Each link of the [hearing chain](../components/hearing.md) is compared with an exact answer or a second program, then with human
ears. Known failures are stored with their size.
```

```{test} Muscle and tendon senses
:id: TST-NRV-002
:status: planned
:links: DES-NRV-002

Spike rates follow the published models for given length, speed, and force.
```

```{test} Computation in the loop
:id: TST-NRV-003
:status: planned
:links: DES-NRV-003

Every kind of rule gives the same commands at the right time, and a private rule never
appears in an export.
```

```{test} Motor neuron pool
:id: TST-NRV-004
:status: planned
:links: DES-NRV-004

Order, firing rate, tiring, and holding time match the published paper.
```

```{test} Full studies
:id: TST-STUDY-001
:status: planned
:links: DES-PLAN-001, DES-RUN-001, DES-CORE-010

Studies E1 to E8 run from all three interfaces and meet their limits.
```
