# Planned tests in detail

201 tests, each with its method, what it is compared with, and its limit. All are proposals
until the project owner approves them. None is written as code yet.

```{toctree}
:maxdepth: 1

muscle
project-and-interfaces
geometry-and-mesh
body-and-contact
nerves-and-devices
flow-heat-equations
sound-and-light
runs-and-clusters
results-and-fitting
world
tools
full-studies
```

## How to read a test

| Part | Meaning |
|---|---|
| ID | `TST`, area, and number. Tests from 101 are single tests. Lower numbers are groups in the [test plan](../test-plan.md) |
| Links | Its group, and the requirements that it proves |
| Kind | One of the levels in the test plan |
| D1 to D6 | The [deliverable](../../first-deliverable.md) that needs it. It must also pass in all later ones |
| Do, compare with, pass | What is done, the independent answer, and the limit |

## The first set: tests for deliverable 1

These come first. Product code starts only after the owner approves this set, following
[decision 0017](../../decisions/0017-tests-first.md).

```{needtable}
:filter: type == "test" and "D1" in tags
:columns: id as "Test";title as "Name";status as "State"
:style: table
:sort: id
```

## All tests by deliverable

| Deliverable | Tests added |
|---|---|
| D1 One muscle | 68 |
| D2 Elbow lifts a weight | 25 |
| D3 Skin, touch, and nerves | 28 |
| D4 Warm, tired arm | 21 |
| D5 Arm in a room | 43 |
| D6 Whole body, cluster | 16 |

## Data still to choose

Tests compared with published data need a chosen source before they can run. The source, its
licence, and the part kept back for judging are recorded in
[references](../../references/index.md) first.

| Data | Needed by |
|---|---|
| Human muscle: passive stretch, force and length, force and speed, twitch | TST-MUS-103 to 106 |
| Endurance times | TST-MUS-107 |
| Fingertip contact size and force | TST-MECH-107 |
| Nerve recordings from touch | TST-NRV-105 |
| Muscle warming | TST-FLOW-104 |
| Elbow movement and lever arms | TST-MECH-114, TST-STUDY-101 |
