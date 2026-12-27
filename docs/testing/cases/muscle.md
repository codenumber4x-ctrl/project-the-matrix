# Muscle tests

The first deliverable is finished when these pass.

```{needtable}
:filter: docname == "testing/cases/muscle"
:columns: id as "Test";title as "Name";tags as "Kind"
:style: table
:sort: id
```

```{test} Known answer: stretched bone
:id: TST-MUS-101
:status: approved
:tags: verification, D1
:links: TST-PLAN-001, TST-MECH-001, REQ-PHY-001

**Do:** Stretch a neo-Hookean femur to 1.5 times its length: give its surface the lengthening
and the exact shrinking of its sides.

**Compare with:** Exact stress along the stretch, and no stress sideways.

**Pass:** Error below 0.1 %.
```

```{test} Active muscle at fixed length
:id: TST-MUS-102
:status: approved
:tags: verification, D1
:links: TST-PLAN-001, TST-MECH-002, REQ-PHY-001

**Do:** Hold the surface of a real biceps still, with fibres in one known direction, and set
activation to 0, 0.5, and 1.

**Compare with:** Peak stress times activation, added to the passive stress.

**Pass:** Error below 0.1 %.
```

```{test} Passive stretch
:id: TST-MUS-103
:status: approved
:tags: validation, D1
:links: TST-PLAN-001, TST-MECH-002, REQ-PHY-001

**Do:** Pull the resting muscle slowly to 1.3 times its best length.

**Compare with:** Published human stress and stretch curve, from data not used to set the
material.

**Pass:** Inside the published spread.
```

```{test} Force at fixed lengths
:id: TST-MUS-104
:status: approved
:tags: validation, D1
:links: TST-PLAN-001, TST-MECH-002, REQ-PHY-001

**Do:** Activate fully at seven lengths from 0.7 to 1.3 times the best length.

**Compare with:** Published force and length curve.

**Pass:** Peak within 10 %, best length within 5 %.
```

```{test} Force at fixed loads
:id: TST-MUS-105
:status: approved
:tags: validation, D1
:links: TST-PLAN-001, TST-MECH-002, REQ-PHY-001

**Do:** Let the muscle lift five loads, and record the steady speed.

**Compare with:** Published force and speed curve.

**Pass:** Within 10 % from 0 to 60 % of top speed.
```

```{test} Twitch
:id: TST-MUS-106
:status: approved
:tags: validation, D1
:links: TST-PLAN-001, TST-MECH-002, REQ-PHY-001

**Do:** Give one short nerve signal.

**Compare with:** Published rise and half-fall times.

**Pass:** Within 15 %.
```

```{test} Fatigue in a held contraction
:id: TST-MUS-107
:status: approved
:tags: validation, D1
:links: TST-PLAN-001, TST-MAT-001, REQ-PHY-001

**Do:** Hold 20, 50, and 80 % of full force until it can no longer be held.

**Compare with:** Published endurance times.

**Pass:** Inside the published spread.
```

```{test} Fatigue groups add up
:id: TST-MUS-108
:status: approved
:tags: unit, D1
:links: TST-PLAN-001, TST-MAT-001

**Do:** Run the resting, active, and tired groups for 10 minutes with a changing demand.

**Compare with:** Their sum, which must stay 100 %.

**Pass:** Error below 1e-9.
```

```{test} Finer mesh
:id: TST-MUS-109
:status: approved
:tags: verification, D1
:links: TST-PLAN-001, TST-MESH-001, REQ-MESH-003

**Do:** Repeat the fixed-length test with elements half the size.

**Compare with:** The coarser answer.

**Pass:** Peak force changes by less than 2 %.
```

```{test} Energy balance
:id: TST-MUS-110
:status: approved
:tags: verification, D1
:links: TST-PLAN-001, TST-MECH-001

**Do:** Lift one load, and add up work by the muscle, work on the load, and stored and lost
energy.

**Compare with:** Zero difference.

**Pass:** Below 1 % of the muscle's work.
```

```{test} Three interfaces, one answer
:id: TST-MUS-111
:status: approved
:tags: end to end, D1
:links: TST-PLAN-001, TST-CORE-001, REQ-START-001

**Do:** Set up and run the same study in the window, command line, and Python.

**Compare with:** Each other.

**Pass:** Identical input files, equal results.
```

```{test} Compare with data and report
:id: TST-MUS-112
:status: approved
:tags: end to end, D1
:links: TST-PLAN-001, TST-VIS-001, REQ-FIT-001, REQ-OUT-001

**Do:** Load a published curve, compare, and save a report.

**Compare with:** An error calculated separately in a spreadsheet.

**Pass:** Same error to 3 digits. The report names versions and sources.
```
