# Full studies

Whole tasks, run from the window, command line, and Python. Cluster runs start with
deliverable 6.

```{needtable}
:filter: docname == "testing/cases/full-studies"
:columns: id as "Test";title as "Name";tags as "Kind, deliverable"
:style: table
:sort: id
```

```{test} E2: Muscle lifts a load
:id: TST-STUDY-101
:status: planned
:tags: end to end, D2
:links: TST-STUDY-001, REQ-RUN-001, REQ-DEV-004

**Do:** Bend an elbow with a 20 N weight in the hand.

**Compare with:** Balance of turning forces, and published elbow data.

**Pass:** Balance within 5 %. The rest inside the published spread.
```

```{test} E1: Warm pipe, without heat
:id: TST-STUDY-102
:status: planned
:tags: end to end, D3
:links: TST-STUDY-001, REQ-DEV-003

**Do:** Press a hand on a pipe.

**Compare with:** Total force, and TouchSim's own answer.

**Pass:** Pressure adds up to the force within 1 %.
```

```{test} E8: Hold and feel
:id: TST-STUDY-103
:status: planned
:tags: end to end, D3
:links: TST-STUDY-001, REQ-DEV-003, REQ-DEV-004

**Do:** A finger holds a slipping weight. Touch nerves raise the muscle drive through a
simple rule.

**Compare with:** The same study with the nerve cut.

**Pass:** The loop holds the weight, and the cut nerve drops it. Each delay is correct.
```

```{test} E1: Warm pipe
:id: TST-STUDY-104
:status: planned
:tags: end to end, D4
:links: TST-STUDY-001, REQ-RUN-001

**Do:** Press on a pipe at 45 °C for 60 s.

**Compare with:** Heat balance.

**Pass:** Within 1 %.
```

```{test} E7: Fit a material
:id: TST-STUDY-105
:status: planned
:tags: end to end, D4
:links: TST-STUDY-001, REQ-FIT-002

**Do:** Fit muscle values to published data, and test on unused data.

**Compare with:** The unused data.

**Pass:** Inside the predicted range.
```

```{test} E3: Robot hears a speaker
:id: TST-STUDY-106
:status: planned
:tags: end to end, D5
:links: TST-STUDY-001, REQ-VIEW-002

**Do:** Play a recording in a room, and listen at both ears.

**Compare with:** Arrival times and loudness calculated by hand.

**Pass:** Within one sample and 1 dB. The sound plays.
```

```{test} E4: Camera sees a scene
:id: TST-STUDY-107
:status: planned
:tags: end to end, D5
:links: TST-STUDY-001, REQ-VIEW-003, REQ-VIEW-004

**Do:** Render the room through the robot's eye.

**Compare with:** Position and size of a test chart.

**Pass:** Within one pixel.
```

```{test} E5: Dust and wind
:id: TST-STUDY-108
:status: planned
:tags: end to end, D5
:links: TST-STUDY-001, REQ-ENV-001

**Do:** Blow dusty air past the arm.

**Compare with:** Number of particles.

**Pass:** All counted. Deposits show on the skin.
```

```{test} E6: Oil through a joint
:id: TST-STUDY-109
:status: planned
:tags: end to end, D6
:links: TST-STUDY-001, REQ-REP-003, REQ-RUN-001

**Do:** Push oil through a channel in a moving joint.

**Compare with:** Mass balance, and pipe formula at rest.

**Pass:** Mass within 0.1 %, pressure within 3 %.
```

```{test} Whole body on a cluster
:id: TST-STUDY-110
:status: planned
:tags: end to end, D6
:links: TST-STUDY-001, REQ-RUN-003

**Do:** Move the body with one hand in full detail.

**Compare with:** The hand solved alone with the same movement.

**Pass:** Force within 5 %.
```
