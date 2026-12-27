# Blender

**Result:** works with limits

This page covers Blender and the public Z-Anatomy model. No model data is kept in this repository.

## Tested

| Item | Value |
|---|---|
| Version really installed | Blender 5.3.0 |
| Source | download.blender.org, checksum matched |
| Install size | 407 MB to download, 1.3 GB unpacked |
| Install time | 3 s to download, 24 s to unpack |
| Model | Z-Anatomy/Models-of-human-anatomy, commit 4a317a3b7518, `Z-Anatomy.zip`, 87 MB, holding `Startup.blend`, 307 MB |
| Date | 27 December 2026 |

## How to repeat

```
git clone --depth 1 https://github.com/Z-Anatomy/Models-of-human-anatomy
unzip Models-of-human-anatomy/Z-Anatomy.zip -d MODEL_FOLDER
blender -b --factory-startup -Y MODEL_FOLDER/Z-Anatomy/Startup.blend -P inputs/blender/z_anatomy_arm.py -- STL_FOLDER
```

`-Y` stops the scripts stored in the model file from running. Keep MODEL_FOLDER and STL_FOLDER outside the repository.

## Results

There were no exact values to compare with, so these are measurements. The one comparison: the long head's volume was 109.68 ml in Blender and 109.68 ml when the exported STL was read by another program. Run time 42 s.

| Fact | Value |
|---|---|
| Saved by | Blender 3.5 |
| Units | Metres inside. The screen shows centimetres. Z is up, and the right side has negative X |
| Objects | 7184: 4569 meshes, 1660 text labels, 951 curves, 3 lights, 1 camera |
| Collections | 1944. Main ones: `1: Skeletal system`, `2: Muscular insertions`, `3: Joints`, `4: Muscular system`, `5: Cardiovascular system`, `6: Lymphoid organs`, `7: Nervous system & Sense organs`, `8: Visceral systems`, `9: Regions of human body` |
| Name endings | `.r` right, `.l` left. `.or`, `.ol`, `.er`, `.el` are small attachment patches: muscle origin and end |
| Right-side meshes in `4: Muscular system` | 314 with more than 50 polygons: 278 closed, 65 with crossing triangles |

Right arm. None of these parts has modifiers.

| Object | Triangles | Open edges | Crossing pairs | Separate pieces | Volume (ml) |
|---|---|---|---|---|---|
| `Scapula.r` | 25326 | 0 | 3 | 26 | 80.6 |
| `Clavicle.r` | 1550 | 0 | 0 | 13 | 31.7 |
| `Humerus.r` | 4280 | 4 | 0 | 1 | 172.4 |
| `Ulna.r` | 904 | 0 | 0 | 1 | 42.5 |
| `Radius.r` | 784 | 0 | 0 | 1 | 44.9 |
| `Long head of biceps brachii.r` | 3218 | 0 | 0 | 1 | 109.7 |
| `Short head of biceps brachii.r` | 2696 | 0 | 1 | 1 | 83.4 |
| `Brachialis muscle.r` | 3478 | 0 | 0 | 1 | 83.7 |
| `Brachioradialis muscle.r` | 7312 | 0 | 2 | 1 | 87.6 |

The humerus is 318 mm long. "Crossing pairs" leaves out triangles that touch at a corner, so small faults there can be missed.

**Neighbouring parts overlap.** The two biceps heads cross in 1983 triangle pairs, the long head and brachialis in 1305, and brachialis and humerus in 129. The volumes are small: 0.14 ml between the heads, and 0.16 ml between biceps and brachialis.

The exported biceps and humerus were then meshed. See `ftetwild.md`.

## Trouble and fixes

| What happened | Cause | Fix |
|---|---|---|
| No object is called just "biceps" | It is two objects, one for each head. `Biceps brachii muscle.j` is only a label line | Join the two heads with Manifold |
| Left parts would come out inside out | Left arm parts reuse the right mesh with scale -1 | Reverse the triangles when the matrix determinant is negative |
| Scale sign disagrees with the side in the name for 249 objects | Not examined one by one | Do not work out the side from the scale. Use the name, and check the position |
| 13 attachment patches belong to a bone on the other side, for example `Short head of biceps brachii.ol` belongs to `Scapula.r` | Naming faults in the model | Check the parent bone's side for every attachment |
| 6 of the 1956 left or right meshes have no twin, for example `Iliocostalis colli muscle.r` | Missing or differently named in the model | Mirror the other side |
| Attachment patches are open sheets | They rely on Solidify and Subdivision modifiers | Export with modifiers applied, or use them only to mark where a muscle attaches |
| The humerus leaks | 4 open edges and 2 edges with more than two triangles | fTetWild repaired it. Manifold refuses it |

## What this means for the plan

- The arm can be taken out with no window and no hand work.
- **Overlaps between neighbours must be settled before tissue is meshed.** Decide which part wins, or leave a gap. This step is not yet in the plan's geometry work.
- The attachment patches give muscle origins and ends, which the muscle models need. Their sides must be checked.
- The scapula and clavicle hold many separate pieces. Look at them before meshing.
- Licence: the model's page says CC BY-SA 4.0, but `License.txt` now points to an outside document for the full terms. We did not read it. Someone should before release.
- The inner-ear and kidney models are non-commercial. We exported only the nine parts above.
