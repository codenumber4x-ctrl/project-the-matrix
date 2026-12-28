# User journey

Status: **approved as a starting point** on 27 December 2026. This is the first requirements page. It follows one engineer
from opening the platform to sharing a result. It says what the platform must do, not how.

Each requirement has an ID, a coverage item from `PLAN.md` (`C1` to `C17`), and a check
that shows it works. To add or edit one, see `planning-tools.md`.

## Who uses it

| User | Mainly wants to |
|---|---|
| Robot designer | Test a design before building it |
| Researcher | Study a physical effect, or write and fit new equations |
| Sensor or actuator engineer | See how a device behaves on a real body |
| Controls engineer | Test a controller against realistic signals |
| Tool developer | Add a solver, device, or importer |

## The journey

```mermaid
flowchart TD
  A[1 Open] --> B[2 Import robot] --> C[3 Repair] --> D[4 Mesh]
  D --> E[5 Set physics] --> F[6 Add sensors and actuators]
  F --> G[7 Choose environment] --> H[8 Solve]
  H --> I[9 View, hear, render] --> J[10 Compare and fit] --> K[11 Export]
  D -- poor quality --> C
  H -- failed check --> E
  J -- improve --> E
```

Steps can be repeated, skipped, or done in another order. A user studying one pipe needs no
robot, and a user with a finished mesh starts at step 5.

## 1. Open

**The user:** Starts the platform and creates or opens a project, from the GUI, command line, or Python.

**What can go wrong:** The project was made with a newer version, or with a tool that is not installed.

```{req} Same project from every interface
:id: REQ-START-001
:status: approved
:tags: C11

The GUI, command line, and Python open the same project and offer the same functions.

**Check:** one study set up in each gives the same project file and result.
```

```{req} Projects never open half-broken
:id: REQ-START-002
:status: approved
:tags: C13

If a tool or plugin is missing, the project still opens and names what is missing.

**Check:** open a project without its solver installed.
```

```{req} Work is not lost
:id: REQ-START-003
:status: approved
:tags: C11

Saving is safe against a crash, and every change can be undone.

**Check:** stop the program during a save, then reopen the project.
```

```{req} Everyone can operate it
:id: REQ-START-004
:status: approved
:tags: C11

Every action works from the keyboard. Text can be enlarged, and no meaning depends on
colour alone.

**Check:** complete a full study without a mouse, at 200% size, and in a simulation of
colour blindness.
```

```{req} Familiar names
:id: REQ-START-005
:status: approved
:tags: C11

Windows, commands, and Python use the names known from common simulation and 3D programs. A
tool's feature keeps the tool's own name.

**Check:** compare every label with the agreed list of names.
```

```{req} Start and stop anywhere
:id: REQ-OPEN-001
:status: approved
:tags: C2

Any step can be done alone, on a file made elsewhere, without a project or the steps before
it. A user can return to an earlier step at any time. Later results are marked out of date, not
deleted.

**Check:** mesh an STL, repair a scan, solve a finished input file, and view a result made
elsewhere, each alone. Then change a shape after solving, and solve again.
```

```{req} Everything can leave the platform
:id: REQ-OPEN-002
:status: approved
:tags: C13

Shapes, environments, meshes, results, and solver input files can be exported at any step, in
open formats that other programs read. The export says what the format cannot hold.

**Check:** open each export in another program, and compare sizes, groups, and values.
```

```{req} Everyday editing
:id: REQ-EDIT-001
:status: approved
:tags: C11

Save, revert, duplicate, delete, suppress, comment on, and tag any item, and take items from
another project. Each can be undone, as in other engineering programs.

**Check:** copy a study, suppress a muscle in the copy, and undo both.
```

```{req} Exact selection
:id: REQ-EDIT-002
:status: approved
:tags: C2, C11

Select parts, faces, edges, points, elements, or nodes, by click, area, or rule. A rule can be
kept as a named region.

**Check:** select one side of a bone with thousands of faces in three steps.
```

```{req} Local axes and exact placing
:id: REQ-EDIT-003
:status: approved
:tags: C2, C3

Place, load, and measure along the axes of a part, not only of the world.

**Check:** a load along the forearm stays along it while the elbow turns.
```

```{req} Values with names
:id: REQ-EDIT-004
:status: approved
:tags: C7, C11

Give a value a name or a formula, and use it in any field, sweep, or fit. Units are checked.

**Check:** change one parameter, and see every place that uses it change.
```

```{req} Repeated work without code
:id: REQ-EDIT-005
:status: approved
:tags: C11

Record actions as a macro, and start it from a key or button.

**Check:** record a mesh check on one part and run it on another.
```

```{req} Settings are easy to find and undo
:id: REQ-START-006
:status: approved
:tags: C11

Search all settings, show only changed ones, reset one, and move them to another computer. Keep
user and project settings apart.

**Check:** find, change, and reset a setting without knowing its page.
```

```{req} Long work and faults can be followed
:id: REQ-START-007
:status: approved
:tags: C11, C12, C13

Tell the user when a run ends or fails. Keep logs, start without plugins, and work behind a
company proxy.

**Check:** find a faulty plugin among ten without reading code.
```

## 2. Import the robot

**The user:** Loads a robot with many parts: CAD, scans, meshes, or an existing robot description.

**What can go wrong:** Units are unclear, parts are missing, or the format loses the joints.

```{req} Any robot can be imported
:id: REQ-IMP-001
:status: approved
:tags: C1, C2

Accept CAD, surface meshes, and robot descriptions, without assuming a body type.

**Check:** import a wheeled, a legged, an arm, and a muscle-driven robot.
```

```{req} Assembly structure is kept
:id: REQ-IMP-002
:status: approved
:tags: C2

Keep part names, hierarchy, positions, and joints where the format holds them, and report what was lost.

**Check:** compare the part list with the source.
```

```{req} Originals are never changed
:id: REQ-IMP-003
:status: approved
:tags: C2

Keep the imported file as it was. Repairs are made on a copy.

**Check:** the original is identical after a full workflow.
```

```{req} Whole environments can be loaded
:id: REQ-IMP-004
:status: approved
:tags: C1

Load a complete room or street from common scene formats, with its objects, lights, and
cameras, and list what is still missing for each kind of physics.

**Check:** load the same room from three formats.
```

```{req} Changed files can be refreshed
:id: REQ-IMP-005
:status: approved
:tags: C2

Read a changed file again and keep regions, loads, and materials that still fit. Find files that
were moved.

**Check:** lengthen a bone in CAD, refresh, and run the study without setting it up again.
```

## 3. Repair

**The user:** Finds and fixes holes, overlaps, and gaps, then names the regions used later.

**What can go wrong:** An automatic repair changes the shape too much.

```{req} Problems are found and shown
:id: REQ-REP-001
:status: approved
:tags: C2

Detect holes, self-intersections, overlapping parts, and gaps, and show each in the 3D view.

**Check:** a test model with known faults reports all of them.
```

```{req} Repairs are measured
:id: REQ-REP-002
:status: approved
:tags: C2

Repair automatically or by hand, and report how far the surface moved.

**Check:** reported change matches an independent comparison.
```

```{req} Fluid spaces can be extracted
:id: REQ-REP-003
:status: approved
:tags: C2, C4

Create the space inside pipes and around the robot as its own region.

**Check:** extracted volume of a known pipe is correct.
```

## 4. Mesh

**The user:** Creates meshes suited to each kind of physics and checks their quality.

**What can go wrong:** Thin parts, touching parts, or too many elements for the computer.

```{req} Each physics gets a suitable mesh
:id: REQ-MESH-001
:status: approved
:tags: C2

Support volume, shell, beam, boundary-layer, and grid meshes from one geometry.

**Check:** one part is meshed for structure, flow, and sound.
```

```{req} Bad meshes are stopped
:id: REQ-MESH-002
:status: approved
:tags: C2

A study cannot run with inverted elements. Other quality problems give a warning and a location.

**Check:** a mesh with one inverted element is refused.
```

```{req} Mesh dependence can be tested
:id: REQ-MESH-003
:status: approved
:tags: C2, C14

Repeat a study on finer meshes and show how the result changes.

**Check:** a known problem converges at the expected rate.
```

## 5. Set the physics

**The user:** Chooses materials, contact, loads, boundary and initial conditions, and how detailed each part is.

**What can go wrong:** A condition is missing, units are mixed, or a model is used outside its valid range.

```{req} All physics areas are available
:id: REQ-PHY-001
:status: approved
:tags: C3, C4, C5

Offer flexible multibody FEA, soft tissue, contact, impact, flow, heat, particles, sound, and light.

**Check:** one example project exists for each.
```

```{req} Every feature of a tool is reachable
:id: REQ-PHY-002
:status: approved
:tags: C13

Expose all materials, conditions, and options of an included solver, not a selection.

**Check:** compare the platform's list with the solver's own.
```

```{req} Detail is chosen per part
:id: REQ-PHY-003
:status: approved
:tags: C9

Set each part from simple to advanced without rebuilding the robot.

**Check:** switch one part between rigid and flexible.
```

```{req} Users can write their own equations
:id: REQ-PHY-004
:status: approved
:tags: C7

Accept custom PDEs, ODEs, and systems of ODEs, and check units and missing conditions.

**Check:** solve a user-written heat equation with a known answer.
```

```{req} Every function of every tool
:id: REQ-TOOL-001
:status: approved
:tags: C11

Every function and setting of every included mesher, solver, renderer, viewer, and analysis
tool can be used from the GUI, command line, and Python.

**Check:** compare the platform's list with each tool's own, and call the same function in
all three ways.
```

```{req} Contacts are suggested
:id: REQ-PHY-005
:status: approved
:tags: C3

Find surfaces close enough to touch, and suggest how they meet. The user decides, and friction is
never guessed.

**Check:** all touching pairs of the arm are listed, and no others.
```

## 6. Add sensors and actuators

**The user:** Places sensors and actuators on or in the body and defines how they turn physics into signals, or signals into force.

**What can go wrong:** A sensor sits on a region that has no result for it to measure.

```{req} Any device can be defined
:id: REQ-DEV-001
:status: approved
:tags: C1, C6

Build a sensor or actuator from a formula, table, circuit, ODE, or PDE.

**Check:** add a new device without changing the platform.
```

```{req} Devices can be spread over the body
:id: REQ-DEV-002
:status: approved
:tags: C6

Place devices singly or with a varying density over a surface or volume.

**Check:** the device count over a region matches its density.
```

```{req} The full signal path is modelled
:id: REQ-DEV-003
:status: approved
:tags: C6

Follow a signal from the physics, through electronics, to the controller's input.

**Check:** each stage can be viewed on its own.
```

```{req} Motion can be recorded or driven
:id: REQ-DEV-004
:status: approved
:tags: C6

Move the robot from recorded motion, or from the actuators' own physics.

**Check:** the same movement runs both ways.
```

```{req} A sound can be followed to the nerve
:id: REQ-HEAR-001
:status: proposed
:tags: C5, C6, C17

Follow a sound from the air through the outer ear, eardrum, small bones, and cochlea to the voltage of the hair cells
and the spikes of the hearing nerve. Every value on the way can be viewed.

**Check:** the hearing threshold is compared with the measured one, and each link with human ears.
```

```{req} Each link of hearing can be simple or exact
:id: REQ-HEAR-002
:status: proposed
:tags: C8, C9, C17

Choose a table, a circuit, a line, or true 3D anatomy for each link by itself. The others stay as they are.

**Check:** replace one link, and run the rest unchanged.
```

```{req} Hearing results say what they rest on
:id: REQ-HEAR-003
:status: proposed
:tags: C14, C17

Show which values come from people, from animals, or from a fit, in which range they hold, and which comparisons
with people failed.

**Check:** a result above the valid level carries a warning, and known failures are listed beside it.
```

```{req} Ear shapes stay apart
:id: REQ-HEAR-004
:status: proposed
:tags: C13, C17

Keep ear shapes and all that is made from them private, with their licence. Name what a shape lacks, and never draw it.

**Check:** export a project with ear shapes, and ask for a part that is missing.
```

## 7. Choose the environment

**The user:** Loads or builds a house, street, laboratory, or other scene, with air, heat, light, sound sources, and dust.

**What can go wrong:** The scene looks right but has no physical materials.

```{req} Any environment can be used
:id: REQ-ENV-001
:status: approved
:tags: C1

Load or build a scene and place any robot in it.

**Check:** the same robot runs in two different scenes.
```

```{req} Scenes are physical, not only visual
:id: REQ-ENV-002
:status: approved
:tags: C4, C5

Give surfaces the properties each study needs, and list those that are missing.

**Check:** a study with a missing property names the surface.
```

```{req} Sound sources can be loaded
:id: REQ-ENV-003
:status: approved
:tags: C5

Place a recorded sound with a stated loudness.

**Check:** level at a known distance is correct in open air.
```

```{req} Realistic places are ready to use
:id: REQ-ENV-004
:status: approved
:tags: C1, C10, C13

Offer openly licensed rooms, streets, objects, and materials that have physical values as well as textures.

**Check:** contact, heat, sound, and light studies run in a library room without adding a value.
```

## 8. Solve

**The user:** Chooses which physics to run, in what order, and where: laptop or cluster.

**What can go wrong:** Not enough memory, disk, or GPU; a solver fails; coupled solvers become unstable.

```{req} Physics run alone or together
:id: REQ-RUN-001
:status: approved
:tags: C8

Run one physics alone, in sequence, or coupled.

**Check:** one project runs in all three ways.
```

```{req} Resources are checked first
:id: REQ-RUN-002
:status: approved
:tags: C12

Estimate memory, disk, and processors, and check the GPU, before starting.

**Check:** a study too large for the computer is refused with a reason.
```

```{req} Laptop and cluster give the same answer
:id: REQ-RUN-003
:status: approved
:tags: C12

Run the same project on either, using Slurm on a cluster.

**Check:** results agree within a stated tolerance.
```

```{req} Long runs can continue
:id: REQ-RUN-004
:status: approved
:tags: C12

Save progress during a run and continue after a stop.

**Check:** a stopped and continued run matches an unbroken one.
```

```{req} Failures are explained
:id: REQ-RUN-005
:status: approved
:tags: C12

Say what failed, where, and what to try. Never change the physics without telling the user.

**Check:** force each known failure and read the message.
```

```{req} Results are chosen and followed
:id: REQ-RUN-006
:status: approved
:tags: C10, C12

Choose which values to store, where, and how often. Follow chosen values while a run goes on, and
stop at a limit.

**Check:** a run with fewer stored values gives the same answer in a smaller file.
```

## 9. View, hear, and render

**The user:** Explores fields, plots, and signals, listens to what the robot hears, and renders realistic images.

**What can go wrong:** Results are too large to load, or a picture suggests more accuracy than the study has.

```{req} Results can be explored in full
:id: REQ-VIEW-001
:status: approved
:tags: C10

Offer slices, probes, streamlines, plots, and animation over the body and through time.

**Check:** read a known value at a chosen point and time.
```

```{req} What the robot hears can be played
:id: REQ-VIEW-002
:status: approved
:tags: C5, C10

Compute the sound reaching each sensor, and play and plot it.

**Check:** an echo arrives at the calculated time.
```

```{req} What the robot sees can be rendered
:id: REQ-VIEW-003
:status: approved
:tags: C5, C10

Trace light through the camera's lens to its sensor, and show how changes to the camera change the image.

**Check:** a lens with a known focal length forms the correct image.
```

```{req} Realistic images can be rendered
:id: REQ-VIEW-004
:status: approved
:tags: C10

Render the scene with control of cameras, lights, and materials.

**Check:** a finished study renders without rebuilding the scene.
```

```{req} Realism is measured, not claimed
:id: REQ-VIEW-005
:status: approved
:tags: C10, C14

Compare a render with a photograph of the same place, and show where they differ.

**Check:** a rebuilt room passes the limits set before the comparison.
```

### Step through the world

**The user:** Watches the robot move through a room or street, one step at a time, and changes something to see how it reacts.

**What can go wrong:** The robot reacts to a picture that a real eye could not have seen yet, or the scene is too large to solve.

```{req} The robot can be stepped through a realistic place
:id: REQ-WLD-001
:status: approved
:tags: C1, C10, C16

Step forward, run until something happens, go back to a saved moment, and continue differently. Show the place realistically, and the inside of the body at the same moment.

**Check:** a run continued from a saved moment equals the run without a stop.
```

```{req} The robot reacts to what it senses
:id: REQ-WLD-002
:status: approved
:tags: C5, C6, C16

Let the user's rule use sight, hearing, touch, and muscle senses while the simulation runs, each with its true delay.

**Check:** a reaction to light starts after the sum of the known delays.
```

```{req} Rooms and streets can be large
:id: REQ-WLD-003
:status: approved
:tags: C1, C12, C16

Use full detail near the robot and less far away, and show which is used where.

**Check:** full and mixed detail agree within a stated limit.
```

```{req} The view is easy to control
:id: REQ-VIEW-006
:status: approved
:tags: C10, C11

Show, hide, and see through parts, fit the view, save views, and link several. None of this
changes the model.

**Check:** save a view on one run and open it on another.
```

```{req} Results are found and labelled
:id: REQ-VIEW-007
:status: approved
:tags: C10

Find places by their value, plot them over time, label them, and save the view as a picture.

**Check:** find the ten largest stresses and plot them.
```

## 10. Compare and fit

**The user:** Compares runs with each other and with experiments, and finds unknown parameters.

**What can go wrong:** The data cannot determine the parameter, so a good fit means nothing.

```{req} Runs can be compared
:id: REQ-FIT-001
:status: approved
:tags: C10, C14

Show differences in settings and results between runs.

**Check:** two runs with one changed setting show that setting.
```

```{req} Parameters can be fitted to data
:id: REQ-FIT-002
:status: approved
:tags: C7

Fit parameters of built-in and custom equations to measured data, with their uncertainty.

**Check:** recover known parameters from generated data.
```

```{req} Unreliable fits are flagged
:id: REQ-FIT-003
:status: approved
:tags: C7

Warn when the data cannot determine a parameter.

**Check:** fit data that lacks the needed information.
```

## 11. Export and share

**The user:** Exports data, images, sound, and reports, and hands the project to someone else.

**What can go wrong:** Someone else cannot repeat the result, or private data is shared by mistake.

```{req} Results can be repeated
:id: REQ-OUT-001
:status: approved
:tags: C14

Record the versions, settings, and inputs behind every result.

**Check:** another computer repeats a result from the project alone.
```

```{req} Private work stays private
:id: REQ-OUT-002
:status: approved
:tags: C13

Keep private plugins and data out of exports unless the user includes them. Work without internet.

**Check:** export a project that has a private plugin.
```

```{req} Exports use open formats
:id: REQ-OUT-003
:status: approved
:tags: C10, C13

Export data, images, and sound in formats that other software reads.

**Check:** open each export in a separate program.
```

```{req} Opening a project is safe
:id: REQ-OUT-004
:status: approved
:tags: C13

Opening a project or file from someone else never runs its code without permission, and
nothing is sent to others without a clear choice.

**Check:** open a project that contains a script and a plugin. Neither runs until trusted.
```

## Questions for the project owner

Still open. The answers can change the requirements.

1. How large must a study be on a cluster? On a laptop, up to 200,000 elements.
2. How accurate must each kind of physics be, and against which measurements?
3. Which file formats must the first version import? Answered: STL and OBJ now. STEP, ready-made
   meshes, and scenes (OpenUSD, glTF) follow, each with its own test when it is built.
4. Is it enough for controllers to be recorded commands, Python, and C++? ROS comes later.
5. Is anyone missing from the list of users?

## All requirements

This table is filled in when the manual is built.

```{needtable}
:types: req
:columns: id;title;status;tags
:style: table
```
