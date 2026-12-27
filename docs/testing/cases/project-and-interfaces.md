# Project, interface, and security tests

The base that every other part stands on.

```{needtable}
:filter: docname == "testing/cases/project-and-interfaces"
:columns: id as "Test";title as "Name";tags as "Kind"
:style: table
:sort: id
```

```{test} Create, save, and open
:id: TST-CORE-101
:status: approved
:tags: unit, D1
:links: TST-CORE-001, REQ-START-001

**Do:** Create a project, save it, open it, and save it again.

**Compare with:** The first saved files.

**Pass:** Identical text.
```

```{test} Every value keeps its unit
:id: TST-CORE-102
:status: approved
:tags: unit, D1
:links: TST-CORE-002, REQ-IMP-001

**Do:** Enter one length in mm, cm, m, and inch. Add a force to a length.

**Compare with:** The same length in metres.

**Pass:** Equal to 1e-12. The wrong sum is refused with both units named.
```

```{test} Stop while saving
:id: TST-CORE-103
:status: approved
:tags: failure, D1
:links: TST-CORE-002, REQ-START-003

**Do:** Kill the program at 100 random moments during a save.

**Compare with:** The last full save.

**Pass:** The project opens every time, as the old or the new version.
```

```{test} Undo everything
:id: TST-CORE-104
:status: approved
:tags: unit, D1
:links: TST-CORE-001, REQ-START-003

**Do:** Make 200 random edits, undo all, and redo all.

**Compare with:** Project before and after the edits.

**Pass:** Identical both ways.
```

```{test} Missing tool
:id: TST-CORE-105
:status: approved
:tags: failure, D1
:links: TST-CORE-002, REQ-START-002

**Do:** Open a project after removing its solver.

**Compare with:** The project opened with the solver.

**Pass:** It opens. The missing tool and its install command are named.
```

```{test} Old and newer project files
:id: TST-CORE-106
:status: planned
:tags: integration, D2
:links: TST-CORE-002, REQ-START-002

**Do:** Open one project from every earlier format, and one from a newer format.

**Compare with:** Expected contents.

**Pass:** Old ones are upgraded in a copy. The newer one opens read only.
```

```{test} Mistakes in settings files
:id: TST-CORE-107
:status: approved
:tags: unit, D1
:links: TST-CORE-010, REQ-RUN-005

**Do:** Read files with a wrong name, type, unit, and link.

**Compare with:** A list of the planted mistakes.

**Pass:** Each is reported with its line and field.
```

```{test} Start-up with something broken
:id: TST-CORE-108
:status: approved
:tags: failure, D1
:links: TST-CORE-010, REQ-START-002

**Do:** Start without OpenGL, with a damaged settings file, and with a missing solver.

**Compare with:** The start-up list in the mockup.

**Pass:** The window opens, or a clear message says why not. No silent exit.
```

```{test} Same 18 steps
:id: TST-CORE-109
:status: approved
:tags: integration, D1
:links: TST-CORE-010, REQ-START-001

**Do:** Run one study from each interface and read its record.

**Compare with:** The step list in the program flow.

**Pass:** Same steps in the same order.
```

```{test} Record and replay
:id: TST-CORE-110
:status: approved
:tags: integration, D1
:links: TST-CORE-011, REQ-OUT-001

**Do:** Make a study in the window. Write its actions as a script. Run the script without a window.

**Compare with:** The project and result made in the window.

**Pass:** Same project text. Results agree within the study's limit.
```

```{test} Every function in every interface
:id: TST-CORE-111
:status: approved
:tags: contract, D1
:links: TST-CORE-011, REQ-START-001

**Do:** List the core's commands, and those reachable from the window, command line, and Python.

**Compare with:** The core's list.

**Pass:** None is missing.
```

```{test} Whole study from a terminal
:id: TST-CORE-112
:status: approved
:tags: integration, D1
:links: TST-CORE-011, REQ-START-001

**Do:** Run the one-muscle study using single commands only, up to the report.

**Compare with:** The same study made in the window.

**Pass:** Same project and result. A picture and a report are written.
```

```{test} Computer without a screen
:id: TST-CORE-113
:status: approved
:tags: failure, D1
:links: TST-CORE-011, REQ-START-002

**Do:** Remove the display. Run `matrix`, then a check, a run, and a picture.

**Compare with:** The same commands with a display.

**Pass:** The first explains and ends with code 2. The others work, and the picture agrees within its noise.
```

```{test} Exit codes
:id: TST-CORE-114
:status: approved
:tags: failure, D1
:links: TST-CORE-011, REQ-RUN-005

**Do:** Cause a wrong option, a failed check, a solver failure, and a missing tool.

**Compare with:** The list of exit codes.

**Pass:** Codes 2, 3, 4, and 5. Never 0.
```

```{test} Every screen in the mockup exists
:id: TST-GUI-101
:status: approved
:tags: GUI, D1
:links: TST-GUI-001, TST-CORE-001, REQ-START-001

**Do:** Open each page and window that belongs to the deliverable.

**Compare with:** The list in the mockup.

**Pass:** All open. Names match.
```

```{test} Empty, busy, error, and missing states
:id: TST-GUI-102
:status: approved
:tags: GUI, D1
:links: TST-GUI-001, TST-ADP-001, REQ-RUN-005

**Do:** Force the four states on each page.

**Compare with:** The mockup.

**Pass:** Each state shows, and names what to do next.
```

```{test} Window stays usable
:id: TST-GUI-103
:status: approved
:tags: performance, D1
:links: TST-CORE-010, REQ-START-001

**Do:** Measure delay after a click while a solver uses all cores.

**Compare with:** No other program.

**Pass:** Below 0.1 s for 95 % of clicks.
```

```{test} Keyboard only
:id: TST-GUI-104
:status: approved
:tags: GUI, D1
:links: TST-GUI-001, REQ-START-004

**Do:** Complete the one-muscle study without a mouse.

**Compare with:** The same study with a mouse.

**Pass:** Same project file.
```

```{test} Large text and colour blindness
:id: TST-GUI-105
:status: approved
:tags: GUI, D1
:links: TST-GUI-001, REQ-START-004

**Do:** Show each page at 200 %, and in three simulations of colour blindness.

**Compare with:** The same page at 100 %.

**Pass:** No text is cut off. No meaning depends only on colour.
```

```{test} Several screen sizes
:id: TST-GUI-106
:status: approved
:tags: GUI, D1
:links: TST-GUI-001, REQ-START-004

**Do:** Show each page at 1280 by 720 and 2560 by 1440.

**Compare with:** The mockup.

**Pass:** Nothing overlaps or is out of reach.
```

```{test} Unknown project runs nothing
:id: TST-SEC-101
:status: approved
:tags: security, D1
:links: TST-SEC-001, REQ-OUT-004

**Do:** Open a project with a script and a plugin that each write a file.

**Compare with:** The list of files before opening.

**Pass:** No file is written until trust is given.
```

```{test} Damaged and hostile files
:id: TST-SEC-102
:status: planned
:tags: security, D2
:links: TST-SEC-001, REQ-OUT-004

**Do:** Give the readers thousands of randomly damaged STL, STEP, and project files.

**Compare with:** No other program.

**Pass:** Only the reader process may stop. The window and project survive.
```

```{test} No silent network use
:id: TST-SEC-103
:status: approved
:tags: security, D1
:links: TST-SEC-001, REQ-OUT-002

**Do:** Record all connections during a full study.

**Compare with:** An empty list.

**Pass:** No connection.
```

```{test} Changed download
:id: TST-SEC-104
:status: planned
:tags: security, D2
:links: TST-SEC-001, REQ-OUT-004

**Do:** Offer a tool package with one changed byte.

**Compare with:** Its published fingerprint.

**Pass:** Refused and deleted. The old version stays.
```

```{test} One word for one thing
:id: TST-GUI-107
:status: planned
:tags: unit, D2
:links: TST-GUI-002, REQ-START-005

**Do:** Collect every label from the window, command line, Python, and help.

**Compare with:** The agreed list of names.

**Pass:** No label is missing, and no thing has two names.
```
