# Planned tests in detail

277 tests, each with its method, what it is compared with, and its limit. The 68
for deliverable 1 were approved by the project owner on 27 December 2026. The others are
proposals. Which ones have code is shown by `python3 tests/check_ids.py`.

```{toctree}
:maxdepth: 1

muscle
project-and-interfaces
everyday-work
geometry-and-mesh
body-and-contact
nerves-and-devices
hearing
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

These come first, and are approved. A limit changes only with a written reason and the owner's
agreement, following [decision 0017](../../decisions/0017-tests-first.md).

Every test uses real anatomy. We make no 3D shapes of our own, as
[decision 0020](../../decisions/0020-whole-body-first.md) says. Later tests that still name a block, bar,
or ball are reworded the same way before their deliverable starts.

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
| D2 Elbow lifts a weight | 55 |
| D3 Skin, touch, and nerves | 28 |
| D4 Warm, tired arm | 21 |
| D5 Arm in a room | 55 |
| D6 Whole body, cluster | 18 |
| None yet: [hearing](hearing.md), a test case beside the deliverables | 32 |

## Data still to choose

Tests compared with published data need a chosen source before they can run. The source, its
licence, and the part kept back for judging are recorded in
[references](../../references/index.md) first.

| Data | Needed by |
|---|---|
| Human muscle: [sources proposed](../../references/muscle-data.md), full papers still to read | TST-MUS-103 to 107 |
| Fingertip contact size and force | TST-MECH-107 |
| Nerve recordings from touch | TST-NRV-105 |
| Muscle warming | TST-FLOW-104 |
| Hearing: chosen in [hearing](../../components/hearing.md). The paper of O'Connor and Puria 2008 is still missing | TST-HEAR-102 |
| Elbow movement and lever arms | TST-MECH-114, TST-STUDY-101 |
