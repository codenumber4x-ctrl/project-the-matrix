# Everyday work

Tests for the items found by [comparing menus with other programs](../../interfaces/compared-menus.md).

## Editing

```{test} Edit and undo
:id: TST-EDIT-101
:status: planned
:tags: integration, D2
:links: TST-EDIT-001, REQ-EDIT-001, REQ-VIEW-007

**Do:** Save, duplicate, suppress, tag, comment on, and delete an item, then undo all.

**Compare with:** The project file before.

**Pass:** The same file. A suppressed part is left out of the run, and its results are marked out of date.
```

```{test} Take from another project
:id: TST-EDIT-102
:status: planned
:tags: integration, D2
:links: TST-EDIT-001, REQ-EDIT-001, REQ-OUT-004

**Do:** Take a muscle with its material from another project, as a copy and as a link.

**Compare with:** The muscle in its own project.

**Pass:** Same twitch result. Code that came along does not run until trusted.
```

```{test} Selection by area and rule
:id: TST-EDIT-103
:status: planned
:tags: unit, D2
:links: TST-EDIT-001, REQ-EDIT-002

**Do:** Select by box, lasso, and each rule on a shape with known faces. Grow and invert.

**Compare with:** The known list of faces.

**Pass:** Exactly the same faces.
```

```{test} Axes that move
:id: TST-EDIT-104
:status: planned
:tags: verification, D2
:links: TST-EDIT-001, REQ-EDIT-003

**Do:** Turn the elbow 90° with a load along the forearm axis.

**Compare with:** Hand calculation of the direction.

**Pass:** Error below 0.01°.
```

```{test} Snap and place
:id: TST-EDIT-105
:status: planned
:tags: unit, D2
:links: TST-EDIT-001, REQ-EDIT-003

**Do:** Place a part on a grid, at an angle, and on a surface.

**Compare with:** The exact place.

**Pass:** Error below 1e-9 m. No overlap with the surface.
```

```{test} Parameters and formulas
:id: TST-EDIT-106
:status: planned
:tags: unit, D2
:links: TST-EDIT-001, REQ-EDIT-004

**Do:** Use a parameter in a load, a sweep, and a fit. Try a circle and a wrong unit.

**Compare with:** The same study with plain numbers.

**Pass:** Same input files. The circle and the wrong unit are refused.
```

```{test} Macros
:id: TST-EDIT-107
:status: planned
:tags: GUI, D2
:links: TST-EDIT-001, REQ-EDIT-005

**Do:** Record a mesh check, then run it from a button and from the command line.

**Compare with:** The steps done by hand.

**Pass:** Same project file.
```

```{test} Refresh a changed file
:id: TST-EDIT-108
:status: planned
:tags: integration, D2
:links: TST-EDIT-001, REQ-IMP-005

**Do:** Import a bone, add regions and loads, then refresh from a longer one and from one with a face removed.

**Compare with:** The planted changes.

**Pass:** Regions that still exist are kept. The removed one is named, and none is attached to a wrong face.
```

```{test} Find moved files
:id: TST-EDIT-109
:status: planned
:tags: unit, D2
:links: TST-EDIT-001, REQ-IMP-005

**Do:** Move two files of a project. Put a different file with the same name in the search folder.

**Compare with:** Fingerprints.

**Pass:** Both are found. The false one is refused.
```

```{test} Contacts are found
:id: TST-EDIT-110
:status: planned
:tags: verification, D2
:links: TST-EDIT-001, REQ-PHY-005

**Do:** Search an arm with known touching pairs, at three distances.

**Compare with:** The known pairs.

**Pass:** All are found, and nothing else is added. Friction stays empty.
```

```{test} Repeat the last action
:id: TST-EDIT-111
:status: planned
:tags: GUI, D5
:links: TST-EDIT-001, REQ-EDIT-001

**Do:** Repeat a repair on another part, then change one of its values.

**Compare with:** The same steps by hand.

**Pass:** Same project file.
```

## View and results

```{test} View does not change the model
:id: TST-VIEW-101
:status: planned
:tags: GUI, D2
:links: TST-VIEW-001, REQ-VIEW-006

**Do:** Hide, see through, fit, link, take apart, and open a second window.

**Compare with:** The project file and study input before.

**Pass:** Both unchanged.
```

```{test} Saved views
:id: TST-VIEW-102
:status: planned
:tags: GUI, D2
:links: TST-VIEW-001, REQ-VIEW-006, REQ-VIEW-007

**Do:** Save a view on one run and open it on another. Save both as pictures.

**Compare with:** Camera and colour range of the first.

**Pass:** Identical. Each picture names its run.
```

```{test} Find by value
:id: TST-VIEW-103
:status: planned
:tags: verification, D2
:links: TST-VIEW-001, REQ-VIEW-007

**Do:** Find the ten largest values and those above a limit in a field with a known formula.

**Compare with:** The formula.

**Pass:** The same places and values.
```

```{test} Stored values
:id: TST-VIEW-104
:status: planned
:tags: integration, D2
:links: TST-VIEW-001, REQ-RUN-006

**Do:** Run once with all values stored, and once with few.

**Compare with:** The first run.

**Pass:** Same values where both have them. File size within 10 % of the estimate.
```

```{test} Live values
:id: TST-VIEW-105
:status: planned
:tags: integration, D2
:links: TST-VIEW-001, REQ-RUN-006

**Do:** Follow a force, and stop the run above a limit.

**Compare with:** The stored results.

**Pass:** Same values. The run stops at the first step above the limit and can continue.
```

## Settings, messages, and faults

```{test} Settings
:id: TST-SET-101
:status: planned
:tags: GUI, D2
:links: TST-SET-001, REQ-START-006

**Do:** Search, change, show changed, reset one, export, and import on another computer.

**Compare with:** The first settings file.

**Pass:** Same values. No password or private item in the file.
```

```{test} Which setting wins
:id: TST-SET-102
:status: planned
:tags: unit, D2
:links: TST-SET-001, REQ-START-006

**Do:** Set one value as default, user, project, and study.

**Compare with:** The order in the configuration page.

**Pass:** The last level wins, and the window says which.
```

```{test} Messages about runs
:id: TST-SET-103
:status: planned
:tags: integration, D2
:links: TST-SET-001, REQ-START-007

**Do:** Finish one run and stop one, with each way of telling switched on.

**Compare with:** The run's own record.

**Pass:** One message each. The email holds only name and state. Nothing is sent when email is off.
```

```{test} Company network
:id: TST-SET-104
:status: planned
:tags: integration, D2
:links: TST-SET-001, REQ-START-007

**Do:** Install a tool through a test proxy with its own certificate, then with a wrong certificate.

**Compare with:** The same install without a proxy.

**Pass:** The first works. The second is refused and explained.
```

```{test} Faulty plugin
:id: TST-SET-105
:status: planned
:tags: GUI, D2
:links: TST-SET-001, REQ-START-007

**Do:** Put one faulty plugin among ten, and start with plugins off.

**Compare with:** The planted plugin.

**Pass:** Found in at most four rounds. The log names the fault and no private value.
```
