# Result, fitting, and export tests

Numbers shown must be the numbers calculated.

```{needtable}
:filter: docname == "testing/cases/results-and-fitting"
:columns: id as "Test";title as "Name";tags as "Kind"
:style: table
:sort: id
```

```{test} Read a known value
:id: TST-VIS-101
:status: approved
:tags: verification, D1
:links: TST-VIS-001, REQ-VIEW-001

**Do:** Read stress at one point and time.

**Compare with:** The solver's own file.

**Pass:** Equal to stored precision, with the right unit.
```

```{test} Value along a line and in time
:id: TST-VIS-102
:status: approved
:tags: verification, D1
:links: TST-VIS-001, REQ-VIEW-001

**Do:** Plot a linear field.

**Compare with:** A straight line.

**Pass:** Error below 1e-6.
```

```{test} Saved file is complete
:id: TST-VIS-103
:status: approved
:tags: integration, D1
:links: TST-VIS-001, REQ-OUT-001

**Do:** Compare solver output with our VTKHDF file.

**Compare with:** Each other.

**Pass:** Same points, elements, moments, and values.
```

```{test} Far view equals near view
:id: TST-VIS-104
:status: planned
:tags: integration, D6
:links: TST-VIS-001, REQ-VIEW-001

**Do:** Show one result locally and from a cluster.

**Compare with:** Each other.

**Pass:** Same picture and same values.
```

```{test} Large result
:id: TST-VIS-105
:status: planned
:tags: performance, D2
:links: TST-VIS-001, REQ-VIEW-001

**Do:** Turn a view with 2 million elements.

**Compare with:** No other program.

**Pass:** At least 20 pictures per second on the test computer.
```

```{test} Differences between runs
:id: TST-VIS-106
:status: approved
:tags: unit, D1
:links: TST-VIS-001, REQ-FIT-001

**Do:** Compare two runs with one changed setting.

**Compare with:** That setting.

**Pass:** Only that setting is listed.
```

```{test} Exports open elsewhere
:id: TST-VIS-107
:status: planned
:tags: integration, D2
:links: TST-VIS-001, REQ-OUT-003

**Do:** Open each export in a separate program.

**Compare with:** The original values.

**Pass:** Equal within the format's precision.
```

```{test} Repeat from a package
:id: TST-VIS-108
:status: approved
:tags: end to end, D1
:links: TST-VIS-001, REQ-OUT-001

**Do:** Send a package to a clean computer, and run it.

**Compare with:** The first result.

**Pass:** Within solver tolerance.
```

```{test} Private items stay out
:id: TST-VIS-109
:status: approved
:tags: security, D1
:links: TST-VIS-001, REQ-OUT-002

**Do:** Export a project with a private material and plugin.

**Compare with:** A search for their names and values.

**Pass:** None found. The export names how many were left out.
```

```{test} Slices belong to a full 3D result
:id: TST-VIS-110
:status: planned
:tags: verification, D2
:links: TST-VIS-001, REQ-VIEW-001

**Do:** Solve a field that changes in all three directions. Take three slices and one flow line.

**Compare with:** The exact field at the same points.

**Pass:** Equal within the mesh's error. Each slice shows its position.
```

```{test} Known values are found again
:id: TST-FIT-101
:status: planned
:tags: verification, D4
:links: TST-EQN-001, REQ-FIT-002

**Do:** Fit made-up, noisy data 100 times.

**Compare with:** The values used to make the data.

**Pass:** Inside the 90 % range in 83 to 97 of 100.
```

```{test} Data that cannot decide
:id: TST-FIT-102
:status: planned
:tags: verification, D4
:links: TST-EQN-001, REQ-FIT-003

**Do:** Fit data that says nothing about one value.

**Compare with:** That value.

**Pass:** Marked as not known. No single number is given.
```

```{test} Unseen data
:id: TST-FIT-103
:status: planned
:tags: validation, D4
:links: TST-EQN-001, REQ-FIT-002

**Do:** Fit one part of a published data set, and test on the rest.

**Compare with:** The unseen part.

**Pass:** Inside the predicted range.
```

```{test} Simple check of the method
:id: TST-FIT-104
:status: planned
:tags: cross-check, D4
:links: TST-EQN-001, REQ-FIT-002

**Do:** Compare with a full search over a grid for two values.

**Compare with:** Grid answer.

**Pass:** Within 0.1 of the uncertainty.
```
