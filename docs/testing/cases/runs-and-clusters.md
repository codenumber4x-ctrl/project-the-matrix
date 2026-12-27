# Run, coupling, and cluster tests

Studies must finish, continue, or explain why not.

```{needtable}
:filter: docname == "testing/cases/runs-and-clusters"
:columns: id as "Test";title as "Name";tags as "Kind, deliverable"
:style: table
:sort: id
```

```{test} Refuse what does not fit
:id: TST-RUN-101
:status: planned
:tags: unit, D1
:links: TST-RUN-001, REQ-RUN-002

**Do:** Ask for a study that needs 10 times the memory.

**Compare with:** The computer's memory.

**Pass:** Refused before start, with two ways forward.
```

```{test} Estimates are honest
:id: TST-RUN-102
:status: planned
:tags: performance, D1
:links: TST-RUN-001, REQ-RUN-002

**Do:** Compare estimate and use for ten studies.

**Compare with:** Measured memory and time.

**Pass:** Memory within 25 %, time within a factor of 2.
```

```{test} Stop and continue
:id: TST-RUN-103
:status: planned
:tags: integration, D1
:links: TST-RUN-001, REQ-RUN-004

**Do:** Stop a run at half time, and continue it.

**Compare with:** An unbroken run.

**Pass:** Results equal within solver tolerance.
```

```{test} Cancel
:id: TST-RUN-104
:status: planned
:tags: integration, D1
:links: TST-RUN-001, REQ-RUN-004

**Do:** Cancel during a step.

**Compare with:** List of running processes.

**Pass:** All of ours end within 10 s. Saved moments open.
```

```{test} Solver does not settle
:id: TST-RUN-105
:status: planned
:tags: failure, D1
:links: TST-RUN-001, REQ-RUN-005

**Do:** Give a load that no solution can carry.

**Compare with:** Time and place of the failure.

**Pass:** Correct time, place, cause, and next step. The original message is kept.
```

```{test} Solver is killed
:id: TST-RUN-106
:status: planned
:tags: failure, D1
:links: TST-RUN-001, REQ-RUN-005

**Do:** Kill the solver process.

**Compare with:** Last saved moment.

**Pass:** The window stays open and offers to continue.
```

```{test} Disk fills up
:id: TST-RUN-107
:status: planned
:tags: failure, D1
:links: TST-RUN-001, REQ-RUN-005

**Do:** Run on a very small disk.

**Compare with:** Space needed.

**Pass:** Pauses before writing. No damaged file.
```

```{test} Every known failure has a message
:id: TST-RUN-108
:status: planned
:tags: failure, D2
:links: TST-RUN-001, REQ-RUN-005

**Do:** Cause each of the 19 errors in the mockup.

**Compare with:** The mockup's text.

**Pass:** Place, cause, and next step are correct.
```

```{test} Alone, in turn, and joined
:id: TST-RUN-109
:status: planned
:tags: integration, D4
:links: TST-RUN-001, REQ-RUN-001

**Do:** Run muscle and heat in all three ways.

**Compare with:** Each other, with a very weak link.

**Pass:** Within 0.1 %.
```

```{test} Split bar
:id: TST-RUN-120
:status: planned
:tags: coupling, D4
:links: TST-RUN-002, REQ-RUN-001

**Do:** Solve half a heated bar in each of two solvers.

**Compare with:** One solver for the whole bar.

**Pass:** Error below 1e-6.
```

```{test} Force, heat, and mass agree
:id: TST-RUN-121
:status: planned
:tags: coupling, D4
:links: TST-RUN-002, REQ-RUN-001

**Do:** Add up both sides at each exchange, with meshes that differ.

**Compare with:** Each other.

**Pass:** Force and heat within 0.1 %, mass within 0.01 %.
```

```{test} Solvers that never agree
:id: TST-RUN-122
:status: planned
:tags: coupling, D4
:links: TST-RUN-002, REQ-RUN-001, REQ-RUN-005

**Do:** Set an impossible limit.

**Compare with:** preCICE's own record.

**Pass:** Reported as failed, although preCICE ends with code 0.
```

```{test} Flexible bar in a flow
:id: TST-RUN-123
:status: planned
:tags: coupling, D5
:links: TST-RUN-002, REQ-RUN-001

**Do:** Steady Turek and Hron case, FSI1.

**Compare with:** Published movement and drag: 0.821 mm, 14.29 N/m.

**Pass:** Within 3 %.
```

```{test} Exchange step
:id: TST-RUN-124
:status: planned
:tags: coupling, D4
:links: TST-RUN-002, REQ-RUN-001

**Do:** Halve the exchange step twice.

**Compare with:** The finest answer.

**Pass:** Error falls each time.
```

```{test} Job script is accepted
:id: TST-SLM-101
:status: planned
:tags: contract, D6
:links: TST-SLM-001, REQ-RUN-003

**Do:** Create scripts for each job shape, and use Slurm's own test mode.

**Compare with:** Slurm.

**Pass:** All accepted.
```

```{test} Laptop and cluster agree
:id: TST-SLM-102
:status: planned
:tags: integration, D6
:links: TST-SLM-001, REQ-RUN-003

**Do:** Run one study on both.

**Compare with:** Each other.

**Pass:** Within solver tolerance.
```

```{test} Continue after the time limit
:id: TST-SLM-103
:status: planned
:tags: failure, D6
:links: TST-SLM-001, REQ-RUN-004

**Do:** Give a job half the time that it needs.

**Compare with:** An unbroken run.

**Pass:** It saves, starts again, and agrees.
```

```{test} Time limit is not success
:id: TST-SLM-104
:status: planned
:tags: failure, D6
:links: TST-SLM-001, REQ-RUN-005

**Do:** Let a job reach its limit without saving.

**Compare with:** Slurm's state.

**Pass:** Shown as stopped, although Slurm's exit code is 0.
```

```{test} Array with one failure
:id: TST-SLM-105
:status: planned
:tags: integration, D6
:links: TST-SLM-001, REQ-RUN-005

**Do:** Run 40 jobs, of which one must fail.

**Compare with:** The planted one.

**Pass:** Only that one is repeated.
```

```{test} Lost connection
:id: TST-SLM-106
:status: planned
:tags: failure, D6
:links: TST-SLM-001, REQ-RUN-004

**Do:** Cut the network for 10 minutes.

**Compare with:** Jobs on the cluster.

**Pass:** No job is lost or started twice.
```

```{test} Wrong graphics card
:id: TST-SLM-107
:status: planned
:tags: unit, D6
:links: TST-SLM-001, REQ-RUN-002

**Do:** Ask for an NVIDIA-only tool on an AMD computer.

**Compare with:** The cluster file.

**Pass:** Refused, with a suitable queue named.
```

```{test} Container image
:id: TST-SLM-108
:status: planned
:tags: contract, D6
:links: TST-SLM-001, REQ-RUN-003

**Do:** Run each tool inside and outside the image.

**Compare with:** Each other.

**Pass:** Equal within tolerance.
```

```{test} Speed on more cores
:id: TST-SLM-109
:status: planned
:tags: performance, D6
:links: TST-SLM-001, REQ-RUN-003

**Do:** Run one large study on 1, 2, 4, and 8 computers.

**Compare with:** Time on one.

**Pass:** Recorded with each release. A loss over 10 % is reported.
```
