# Examples

Studies only. The shapes are real human anatomy, downloaded on your computer and never stored here.

| Study | Shows |
|---|---|
| [femur-stance.yaml](femur-stance.yaml) | A thigh bone, held at the knee, pressed at the hip with the load of standing on two legs |
| [biceps-contraction.yaml](biceps-contraction.yaml) | A muscle with fibres, held at both ends, that pulls when it is active |

## Before the first run

With Pixi 0.87.0 or newer, as the [main page](../README.md#build-and-test) says. In the folder of the
project, once:

```bash
pixi install
pixi run -e tools ftetwild                        # the mesher
pixi run -e tools febio                           # the solver, takes long
bash packaging/anatomy/fetch_bodyparts3d.sh       # the shapes, 137 MB
pixi run build
```

## Run

```bash
pixi run matrix doctor                            # is everything here?
pixi run matrix check examples/femur-stance.yaml  # mistakes, with line and field
pixi run matrix run examples/femur-stance.yaml
pixi run matrix run examples/biceps-contraction.yaml
```

Each takes about half a minute. A new folder in `runs/` then holds:

| File | Holds |
|---|---|
| `result.vtu` | Movement, reactions, stress, volume ratio, fibres. Open it in ParaView |
| `summary.json` | Main numbers, balance of forces, versions, fingerprints of the inputs, warnings |
| `study.yaml`, `settings.yaml` | The study as it was, and all values that were used, in SI units |
| `mesh.msh` | The mesh, for Gmsh, or for the next run |
| `model.feb`, `points.txt`, `elements.txt`, `model.log`, `messages.txt` | FEBio's own input, output, and messages |

The mesher makes a slightly different mesh each time, so numbers differ a little between runs. To
repeat a run, use its mesh. On one core, the numbers are then identical:

```bash
pixi run matrix run examples/femur-stance.yaml --mesh runs/FOLDER/mesh.msh --cores 1
```

Read the warnings at the end of a run, which also stand in `summary.json`. They name holes in the shape,
places where the skin moved further than allowed, and studies in which nothing acts.

Three settings of a study are not in the examples:

| Setting | Does |
|---|---|
| `mesh: {allow_holes: true}` | Runs a shape with holes. The mesher closes them as it can |
| `material: {valid_for: {strain: [-0.3, 0.6]}}` | The run warns where the material is shortened or stretched further than its values stand for |
| `save:` in a step | When results are kept, beside the end: `{every_steps: 3}`, `{every: 0.1 s}`, or `{at: [0.2 s, 0.5 s]}`. A step lasts 1 s. Open `result.pvd` to see them over time. Such a run can go on after a stop |
| `raw:` in a step | Parts in FEBio's own words, added to the file we write, such as `Control: {time_steps: 20, step_size: 0.05}` |

A study that needs more memory or disk than there is gets refused before anything is written.

A run folder may not lie in the folder of the original shape, and old results are never replaced.

## One file, without a study

```bash
pixi run matrix check .anatomy/bodyparts3d/obj/FJ3368.obj --units mm
pixi run matrix mesh .anatomy/bodyparts3d/obj/FJ3368.obj --units mm --size "6 mm" -o humerus.msh
pixi run matrix check humerus.msh
```

The mesher stops after 10 minutes. `--time "1 h"` gives it longer.

A mesh is refused if its volume differs from the shape by more than 5 %, or its skin moved more than ten times the
allowed distance. The message says what to try. For a shape with a thin tip, that is often a larger `--max-change`.

## A project

A project keeps shapes, meshes, studies, and runs together, with undo. With `matrix` as an
[alias](../README.md#build-and-test), in the folder of the platform:

```bash
matrix new leg
cd leg.matrix
matrix import ../.anatomy/bodyparts3d/obj/FJ3365.obj --units mm --kind bone --name femur
matrix mesh femur --size "6 mm"
matrix study new stance --part femur --mesh "femur mesh"
matrix check stance
matrix run stance                                 # or with --no-wait, then: status, watch, logs, stop
matrix results stance --find "von Mises stress" --largest 3
matrix results stance --picture stance.png        # needs the ParaView of the window
matrix plot stance --value "von Mises stress"
matrix set hand_load=20N                          # a parameter
matrix set "stance.steps[0].conditions[1].value=[0 N, 0 N, -200 N]"
matrix history
matrix undo 2
```

| To | Command |
|---|---|
| See what is in the project | `matrix info` |
| Take the project along as a script | `matrix history --as-python > again.py`, then `matrix python again.py new-folder` |
| Write a shape or mesh to another format | `matrix export femur femur.step` |
| Find and use a function of a tool | `matrix tool search elevation`, `matrix tool describe paraview Elevation`, `matrix tool call paraview Elevation --source runs/run-1/result.vtu --output points.csv --LowPoint "0, 0, 0" --HighPoint "0, 0, 1"` |
| Work in Python with the project | `matrix python` |

`--json` gives every answer for other programs. What deletes or replaces something asks first, and in a script needs
`--yes`. All commands are in `matrix --help`, and their options in `matrix COMMAND --help`.

## The same in Python

```python
import matrix as mx

print(mx.check(".anatomy/bodyparts3d/obj/FJ3368.obj", unit="mm").volume_m3)
mx.mesh(".anatomy/bodyparts3d/obj/FJ3368.obj", "humerus.msh", unit="mm", size="6 mm")

run = mx.run("examples/femur-stance.yaml", "runs/first")
print(run.von_mises_Pa.max(), run.summary["balance"])
```

Start it with `pixi run matrix-python SCRIPT.py`.

A project:

```python
import matrix as mx

leg = mx.new("leg")
femur = leg.import_file(".anatomy/bodyparts3d/obj/FJ3365.obj", units="mm", kind="bone", name="femur")[0]
study = leg.add_study("stance", femur, mesh=femur.mesh(size="6 mm"))
run = study.run(say=print)
print(run["femur"].stress.max(), run.find("von Mises stress", largest=1))
femur.density = "1900 kg/m^3"
leg.undo()
leg.close()
```

`leg.execute(NAME, {INPUTS})` sends any command by its name, and is what the history of the window shows. Each command,
with its inputs, is in the window under Help, Reference.

`mesh_body.py` meshes every bone and muscle of Z-Anatomy, and can be stopped and continued:

```bash
bash packaging/anatomy/fetch_z_anatomy.sh
pixi run matrix-python examples/mesh_body.py runs/body 3    # 3 cores, about an hour
```

## What these results are not

Neither was compared with a measurement.

| Study | Different from a real body |
|---|---|
| Thigh bone | A real one is hollow, spongy at the ends, and stiffer along its length than across. Muscles pull on it, and the hip also pushes inwards. This one is solid, and carries one straight force |
| Biceps | The peak stress was measured in another muscle, the gracilis. The stiffness is a choice, higher than in resting muscle. Tendons are held and cannot stretch. Some elements beside the held ends change their volume by far too much |
| Both | Our elements with four corners bend too little. In our trials, the thigh bone moved 18 % less than with better elements of about the same size |

Sources of all values are in the study files.

## Shapes

"BodyParts3D, (c) The Database Center for Life Science licensed under CC Attribution 4.0
International". Say so wherever you show a result. `summary.json` repeats it.
