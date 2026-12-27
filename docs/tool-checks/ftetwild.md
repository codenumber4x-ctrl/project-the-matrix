# fTetWild

**Result:** works with limits

## Tested

| Item | Value |
|---|---|
| Version really installed | pytetwild 0.4.2, Python 3.13 |
| Source | conda-forge |
| Install size | 6.5 MB |
| Install time | Part of the 40 s shared environment |
| Also tried | wildmeshing 2.0.0 from PyPI, 27 MB, 2 s |
| Date | 27 December 2026 |

Both Python packages install on Python 3.13. `pytetwild` runs fTetWild. `wildmeshing` 2 is a newer, different toolkit from the same group, with other function names. It includes `simwild`, which meshes several regions at once.

## How to repeat

Environment as in `opencascade.md`. The Z-Anatomy STL files come from `blender.md`.

```
python inputs/ftetwild/mesh_surface.py OUTPUT_FOLDER
python inputs/ftetwild/mesh_biceps.py STL_FOLDER OUTPUT_FOLDER
python inputs/common/two_materials.py OUTPUT_FOLDER ftetwild
pip install --no-deps wildmeshing==2.0.0
python inputs/ftetwild/simwild_regions.py OUTPUT_FOLDER
```

## Results

Limits: no inverted elements, smallest quality above 0.1 (1 is a regular tetrahedron), volume error under 1 %, surface movement within the allowed distance. One processor core. The muscle-like spindle is 100 mm long with a radius of 15 mm. "Crossing" is two overlapping spindles in one surface. The first four rows are one run.

| Check | Tetrahedra | Smallest quality | Inverted | Volume error | Largest surface movement (allowed) | Run time | Pass |
|---|---|---|---|---|---|---|---|
| Clean spindle | 5115 | 0.31 | 0 | -0.41 % | 0.05 mm (0.11) | 4.5 s | yes |
| Hole of 12 triangles | 5534 | 0.36 | 0 | -0.41 % | 0.06 mm (0.11) | 4.7 s | yes |
| Crossing | 12564 | 0.31 | 0 | -0.36 % | 0.06 mm (0.11) | 12 s | yes |
| Hole and crossing | 13493 | 0.38 | 0 | -0.38 % | 2.0 mm (0.11) | 18 s | no, surface moved at the hole |
| Z-Anatomy long head of biceps, coarse | 19704 | 0.33 | 0 | -0.43 % | 0.22 mm (0.37) | 25 s | yes |
| Z-Anatomy long head of biceps, fine | 46587 | 0.36 | 0 | -0.15 % | 0.11 mm (0.19) | 70 s | yes |
| Z-Anatomy biceps, both heads joined, coarse | 43282 | 0.38 | 0 | -0.28 % | 0.21 mm (0.37) | 78 s | yes |
| Z-Anatomy humerus, 4 open edges, coarse | 11868 | 0.38 | 0 | -0.44 % | 0.19 mm (0.34) | 21 s | yes |
| Z-Anatomy humerus, fine | 22045 | 0.38 | 0 | -0.05 % | 0.09 mm (0.17) | 40 s | yes |

Volume errors compare with the undamaged input surface. For the humerus they compare with the volume of the surface as given.

Two materials, a muscle inside a skin block:

| Check | Expected | Got | Run time | Pass |
|---|---|---|---|---|
| fTetWild, both surfaces given together | One shared interface | 962 shared faces, closed, no double points. Muscle volume -0.32 %, interface area -0.23 % | 20 s | yes |
| simwild (wildmeshing 2) | One shared interface | 834 shared faces, no double points. Muscle volume -0.58 %, smallest quality 0.39, regions labelled by the tool | 31 s | yes |
| simwild on the two overlapping biceps heads | A mesh within 3 minutes for the whole script | Stopped by our time limit before it finished | over 140 s | not finished |

ParaView opened the clean, hole-and-crossing, two-material and biceps VTU files, and the volumes it calculated agreed.

## Trouble and fixes

| What happened | Cause | Fix |
|---|---|---|
| A file `__tracked_surface.stl`, holding the input shape, appeared in the project's main folder | fTetWild always writes it into the folder it is run from | Run it in a temporary folder. Our scripts now change to the output folder first |
| All elements looked inverted | fTetWild numbers the four points the other way round from VTK | Pass `vtk_ordering=True` |
| The same input gave 5563, 5115, and 5078 tetrahedra in three runs | Not found. It happened even with one thread | Keep the mesh file with its checksum, and do not expect to rebuild it exactly |
| No material labels came back for two materials | `tetrahedralize` returns only points and tetrahedra | Label each tetrahedron afterwards by testing which surface its centre is in, as in `two_materials.py`, or use simwild |
| A filled hole moved 2 mm from the true surface | The movement limit only applies where there is an input surface | Report every hole that was filled, and ask the user to check it |
| Old examples with `wildmeshing.Tetrahedralizer` fail | Version 2 has a new interface | Use `pytetwild`, or the new functions |

## What this means for the plan

- fTetWild is the right first choice for Z-Anatomy, and `pytetwild` 0.4.2 is a working pin.
- It gives 4-point tetrahedra only. If we need 10-point ones, another step must make them.
- **Consider `simwild`** for tissue with many parts. It labels regions and keeps shared interfaces. Its documentation says a run without threads repeats exactly; we did not test that. It was slower, and unproven here on real anatomy.
- Time grows quickly: 20 to 80 s for one part on one core. A whole arm belongs in a background job.
