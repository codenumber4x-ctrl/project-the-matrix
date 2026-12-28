# Tests that every part works

The other pages ask whether the physics is right. This page asks whether the platform itself works: each
button, face, condition, saved moment, tool, and file, alone and together. It follows [decision
0029](../../decisions/0029-every-part-first.md). The owner asked for these tests on 28 December 2026.

Most of them go through a list that the program or the tool gives, so a new command, feature, or button is
tested without a new test.

```{needtable}
:filter: docname == "testing/cases/every-part-works"
:columns: id as "Test";title as "Name";tags as "Kind"
:style: table
:sort: id
```

## The same in window, command line, and scripts

```{test} One path, three ways
:id: TST-CORE-130
:status: planned
:tags: integration
:links: TST-CORE-011, REQ-START-001

**Do:** From an empty project: import, mesh, select a face, set conditions and saving, run, look at
a result, undo, redo, save, close, open. Once with clicks, once on the command line, once in the
scripting window.

**Compare with:** The three project folders, run settings, and results.

**Pass:** Files equal but for times and IDs. With one mesh and one core, numbers equal.
```

```{test} Every command, everywhere
:id: TST-CORE-131
:status: planned
:tags: contract
:links: TST-CORE-011, REQ-START-001

**Do:** Go through the program's own list of commands.

**Compare with:** Its menu or button, its word on the command line, and its Python call.

**Pass:** None is missing in any of the three.
```

```{test} Every command refuses bad input
:id: TST-CORE-132
:status: planned
:tags: failure
:links: TST-CORE-001, REQ-EDIT-001

**Do:** Call every command with each input missing, of the wrong kind, out of range, and unknown.

**Compare with:** The project before the call.

**Pass:** Always a code, a text, and a fix. The project is unchanged. No crash.
```

```{test} Every change can be undone
:id: TST-CORE-133
:status: planned
:tags: integration
:links: TST-EDIT-001, REQ-EDIT-001

**Do:** Do every command that changes a project, then undo and redo it.

**Compare with:** The project files before and after.

**Pass:** Equal, byte for byte.
```

```{test} Several parts in one project
:id: TST-CORE-134
:status: planned
:tags: end-to-end
:links: TST-CORE-011, REQ-RUN-005

**Do:** One project holds a tissue study, a flow study, a picture, and a sound. Run one after the
other, then two at once.

**Compare with:** Each run alone.

**Pass:** Same results. No run changes the files of another.
```

## Every button and field

```{test} Every button does something
:id: TST-GUI-130
:status: planned
:tags: gui
:links: TST-GUI-001, REQ-START-001

**Do:** Click every button and menu line of every page and window.

**Compare with:** The command or window that the code design names for it.

**Pass:** It happens. What is not built is grey and says so.
```

```{test} Every form keeps its values
:id: TST-GUI-131
:status: planned
:tags: gui
:links: TST-GUI-001, REQ-EDIT-002

**Do:** Fill each field of each form, accept, close, and open it again.

**Compare with:** What was typed.

**Pass:** Equal, with unit. A wrong value is marked at the field.
```

```{test} No window ends in a crash
:id: TST-GUI-132
:status: planned
:tags: gui
:links: TST-GUI-001, REQ-START-001

**Do:** Open and close every window on an empty, a full, and a damaged project, 20 times.

**Compare with:** Memory and messages.

**Pass:** No crash, no unknown message, and no steady growth of memory.
```

```{test} The scripting window
:id: TST-GUI-133
:status: planned
:tags: gui
:links: TST-GUI-001, REQ-START-001

**Do:** Type right and wrong lines, a long run, and a loop that never ends.

**Compare with:** The project and the window.

**Pass:** The outline follows each line. Errors are shown. Stop ends the loop. The window stays
usable.
```

## Faces, sides, and volumes

```{test} Faces are picked
:id: TST-GEO-130
:status: planned
:tags: gui
:links: TST-GEO-001, REQ-MESH-002

**Do:** On a real bone, select one face, faces up to an angle, a box, a brush, and by rule.

**Compare with:** The same choice worked out from the shape's own numbers.

**Pass:** The same faces, each time.
```

```{test} Names stay on their faces
:id: TST-GEO-131
:status: planned
:tags: integration
:links: TST-GEO-001, REQ-MESH-002

**Do:** Name a region, then mesh again, finer and coarser.

**Compare with:** Area and middle of the region.

**Pass:** Area within 5 %, middle within one element. If it cannot be found, a message names it.
```

```{test} An empty or doubtful choice
:id: TST-GEO-132
:status: planned
:tags: failure
:links: TST-GEO-001, REQ-MESH-002

**Do:** Use a region with no face, a deleted region, and one that overlaps another.

**Compare with:** The rules of the study.

**Pass:** Refused or warned before a run, with the name of the region.
```

## Every function of the tissue solver

```{test} Every feature has a form
:id: TST-ADP-130
:status: planned
:tags: contract
:links: TST-ADP-001, REQ-PHY-002

**Do:** For each feature in the solver's own list, build the form with its standard values.

**Compare with:** The solver's list of settings.

**Pass:** None is missing. Each has a kind, and a unit where the solver has one.
```

```{test} The solver reads what we write
:id: TST-ADP-131
:status: planned
:tags: contract
:links: TST-ADP-001, REQ-PHY-002

**Do:** Write a small model with each material, condition, load, constraint, contact, and output
that can stand alone, and let the solver read it.

**Compare with:** The solver's own reading.

**Pass:** All are read. Those that need more parts are listed by name with the reason.
```

```{test} Each kind of condition acts
:id: TST-ADP-132
:status: planned
:tags: integration
:links: TST-ADP-001, REQ-PHY-003

**Do:** One short run for each group: held, moved, pressed, pulled, body load, spring, tied,
sliding, rigid, starting value.

**Compare with:** The same run without it.

**Pass:** The result differs in the direction that is expected.
```

```{test} Several parts and materials
:id: TST-ADP-133
:status: planned
:tags: integration
:links: TST-ADP-001, REQ-PHY-001

**Do:** Two real parts with different materials, tied, then sliding.

**Compare with:** Forces on both sides of the contact.

**Pass:** Equal and opposite within 1 %.
```

```{test} Steps and load curves
:id: TST-ADP-134
:status: planned
:tags: integration
:links: TST-ADP-001, REQ-RUN-001

**Do:** Three steps in order, with a curve for each load.

**Compare with:** The curve at each saved time.

**Pass:** Load equals the curve within 0.1 %.
```

```{test} Each physics of the solver
:id: TST-ADP-135
:status: planned
:tags: integration
:links: TST-ADP-001, REQ-PHY-001

**Do:** One small released example each of solid, biphasic, solute, fluid, fluid with solid, and
rigid.

**Compare with:** The solver started by hand with the same file.

**Pass:** Same numbers.
```

```{test} A solver's file, in and out
:id: TST-ADP-136
:status: planned
:tags: integration
:links: TST-ADP-001, REQ-IMP-001

**Do:** Import a released model file, export it, and run both.

**Compare with:** The two results.

**Pass:** Equal within 1e-6. What could not be taken over is listed.
```

## Saving and running

```{test} Saved at the times asked for
:id: TST-RUN-130
:status: planned
:tags: integration
:links: TST-RUN-001, REQ-RUN-002

**Do:** Save every step, every third step, every 0.1 s, and at a list of times, for each solver.

**Compare with:** The times in the saved files.

**Pass:** Exactly those times, and the last one. No others.
```

```{test} A run folder is complete
:id: TST-RUN-131
:status: planned
:tags: integration
:links: TST-RUN-001, REQ-OUT-001

**Do:** End a run, stop one, and kill one, for each solver.

**Compare with:** The list of files in the plan.

**Pass:** Settings, versions, messages, and all finished moments are there and can be opened.
```

```{test} A run can go on
:id: TST-RUN-132
:status: planned
:tags: integration
:links: TST-RUN-001, REQ-RUN-002

**Do:** Stop half way, go on, for each solver that can.

**Compare with:** A run without a stop.

**Pass:** Same final numbers within 1e-6.
```

```{test} Play a result over time
:id: TST-RUN-133
:status: planned
:tags: gui
:links: TST-VIS-001, REQ-VIEW-001

**Do:** Move and play the time slider for each kind of result.

**Compare with:** The value in the saved file at that time.

**Pass:** Equal.
```

```{test} Every filter on every result
:id: TST-RUN-134
:status: planned
:tags: contract
:links: TST-VIS-001, REQ-VIEW-001

**Do:** Offer each viewer filter on one result of each physics.

**Compare with:** The viewer's own list.

**Pass:** All are listed. Those that fit the data give an answer, the others say why not.
```

## Tools can be swapped

```{test} No tool's name in our own parts
:id: TST-TOOL-130
:status: planned
:tags: contract
:links: TST-TOOL-001, REQ-TOOL-001

**Do:** Search the code outside the tools' folders for names of tools.

**Compare with:** The short list of places that are allowed.

**Pass:** None elsewhere.
```

```{test} A stand-in solver
:id: TST-TOOL-131
:status: planned
:tags: contract
:links: TST-TOOL-001, REQ-TOOL-001

**Do:** Add a small solver made for tests, only in a folder of its own, and do the whole path with
it.

**Compare with:** The path with the first solver.

**Pass:** It works in window, command line, and Python. No other file is changed.
```

```{test} Change the tool of a study
:id: TST-TOOL-132
:status: planned
:tags: integration
:links: TST-TOOL-001, REQ-TOOL-001

**Do:** Set up a study, change its solver, mesher, renderer, or sound method, and change back.

**Compare with:** The study before.

**Pass:** Ours is kept. What the other tool lacks is listed. Back again gives the first study.
```

```{test} The same rules for each tool
:id: TST-TOOL-133
:status: planned
:tags: contract
:links: TST-ADP-001, REQ-TOOL-001

**Do:** One set of tests for every tool: missing, wrong version, start, progress, stop, killed, full
disk, spaces in a path, wrong file.

**Compare with:** The same answers from all.

**Pass:** All pass for each tool of a job.
```

## Meshes

```{test} Meshers can be swapped
:id: TST-MESH-130
:status: planned
:tags: integration
:links: TST-MESH-001, REQ-MESH-001

**Do:** Mesh the same real part with each mesher, all with the same size.

**Compare with:** Volume and skin of the shape.

**Pass:** Volume within 1 %, no inside-out element, the same named regions.
```

```{test} A damaged mesh is refused
:id: TST-MESH-131
:status: planned
:tags: failure
:links: TST-MESH-001, REQ-MESH-002

**Do:** Mesh the stored parts that are known to lose their volume.

**Compare with:** The shape before.

**Pass:** Refused with E-MESH when the volume changes by more than 5 %. Nothing is written.
```

## Flow

```{test} A flow from shape to picture
:id: TST-FLOW-130
:status: planned
:tags: end-to-end
:links: TST-FLOW-001, REQ-ENV-001

**Do:** Air past a real hand in a box: import, region, mesh, inlet, outlet, run, slices, and flow
lines.

**Compare with:** Mass that goes in and out.

**Pass:** Equal within 0.1 %. All steps work in all three interfaces.
```

```{test} Every flow condition and model
:id: TST-FLOW-131
:status: planned
:tags: contract
:links: TST-ADP-001, REQ-PHY-002

**Do:** Take each boundary condition, model, scheme, and solver from the tool's own list into a form
and a file.

**Compare with:** The tool's own reading.

**Pass:** All are read, or are listed with the reason.
```

```{test} Heat goes with the flow
:id: TST-FLOW-132
:status: planned
:tags: integration
:links: TST-FLOW-001, REQ-ENV-001

**Do:** A warm hand in cool moving air.

**Compare with:** Heat that leaves the hand, and heat that the air carries out.

**Pass:** Equal within 2 % when steady.
```

## Pictures

```{test} A picture from a project
:id: TST-LGT-130
:status: planned
:tags: end-to-end
:links: TST-LGT-001, REQ-VIEW-002

**Do:** Part, camera, light, material, render, save, open again, render again.

**Compare with:** The first picture.

**Pass:** Same picture with the same seed. Same in all three interfaces.
```

```{test} Every setting of the renderer
:id: TST-LGT-131
:status: planned
:tags: contract
:links: TST-ADP-001, REQ-TOOL-001

**Do:** Take each material, light, camera, and method from the renderer's own list into a form and a
scene.

**Compare with:** The renderer's own reading.

**Pass:** All load, or are listed with the reason.
```

```{test} Settings change the picture
:id: TST-LGT-132
:status: planned
:tags: integration
:links: TST-LGT-001, REQ-VIEW-002

**Do:** More light, a longer lens, another place, another material, more samples.

**Compare with:** The picture before.

**Pass:** Brighter, narrower, moved, other colour, less noise.
```

```{test} A series of pictures
:id: TST-LGT-133
:status: planned
:tags: integration
:links: TST-LGT-001, REQ-VIEW-002

**Do:** Render a result over time, every second moment, and stop it.

**Compare with:** The list of moments.

**Pass:** One picture for each finished moment, with the right number.
```

## Sound

```{test} A sound from a project
:id: TST-SND-130
:status: planned
:tags: end-to-end
:links: TST-SND-001, REQ-VIEW-002

**Do:** Room, source, listener, surfaces, run, listen, save, open again.

**Compare with:** The files.

**Pass:** A WAV file that plays, a table, and the settings. Same in all three interfaces.
```

```{test} Two sound methods, one project
:id: TST-SND-131
:status: planned
:tags: integration
:links: TST-SND-001, REQ-TOOL-001

**Do:** Run the same small room with each method.

**Compare with:** Arrival of the direct sound.

**Pass:** Same time within 0.1 ms.
```

```{test} Settings change the sound
:id: TST-SND-132
:status: planned
:tags: integration
:links: TST-SND-001, REQ-ENV-003

**Do:** Softer walls, a farther source, warmer air.

**Compare with:** The sound before.

**Pass:** Less echo, quieter and later, earlier.
```

## Equations of the user

```{test} Write, check, and run an equation
:id: TST-EQN-130
:status: planned
:tags: end-to-end
:links: TST-EQN-001, REQ-PHY-004

**Do:** Enter a system of ordinary equations, and heat in a real bone as a partial one, with
conditions on named faces.

**Compare with:** A right and a wrong unit, and a missing condition.

**Pass:** The right one runs and saves at its intervals. The wrong ones are refused at their place.
```

```{test} Two solvers for one equation
:id: TST-EQN-131
:status: planned
:tags: cross-check
:links: TST-EQN-001, REQ-TOOL-001

**Do:** Solve the same equation with each tool that can.

**Compare with:** The two answers.

**Pass:** Within 1 %.
```

## Files, names, and values

```{test} Every file kind, there and back
:id: TST-OPEN-130
:status: planned
:tags: contract
:links: TST-OPEN-001, REQ-IMP-001

**Do:** Write and read each file kind we offer, also empty, cut short, and with wrong content.

**Compare with:** The shape, mesh, regions, and units before.

**Pass:** Equal within the file's own exactness. Bad files give a message, never a crash.
```

```{test} Every setting works
:id: TST-SET-130
:status: planned
:tags: integration
:links: TST-SET-001, REQ-EDIT-005

**Do:** Change each program setting, start again, and set it back.

**Compare with:** What the setting promises.

**Pass:** It is kept and has its effect.
```

```{test} Names in every alphabet
:id: TST-CORE-135
:status: planned
:tags: unit
:links: TST-CORE-001, REQ-EDIT-001

**Do:** Projects, parts, and files with spaces, accents, other alphabets, long names, and two equal
names.

**Compare with:** The rules on names.

**Pass:** All work in every part and tool, or are refused with the rule.
```

```{test} Tests reach the code
:id: TST-PLAN-130
:status: planned
:tags: contract
:links: TST-CORE-010, REQ-START-001

**Do:** Measure which lines the tests run, for each part.

**Compare with:** All lines of our own code.

**Pass:** At least 85 % in each part. Every user error in the code has a test.
```
