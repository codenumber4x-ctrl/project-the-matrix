# Manifold

**Result:** works with limits

## Tested

| Item | Value |
|---|---|
| Version really installed | manifold3d 4.0.0, Python 3.13 |
| Source | PyPI. It is not on conda-forge under this name |
| Install size | Not measured separately |
| Install time | Under 1 s |
| Date | 27 December 2026 |

## How to repeat

Environment as in `opencascade.md`, then:

```
python inputs/manifold/boolean.py
```

## Results

Volume limit for the first three rows: 1e-5.

| Check | Expected | Got | Error | Run time | Pass |
|---|---|---|---|---|---|
| Join a cube and a cylinder | 1125.651090 | 1125.651090 | under 1e-15 | 0.07 s for all | yes |
| Cut the cylinder from the cube | 874.348910 | 874.348910 | under 1e-15 | | yes |
| Common part | 125.651090 | 125.651090 | 1e-16 | | yes |
| Two overlapping muscles: sum minus overlap equals joined | equal | equal | 8e-12 | | yes |
| Surface with 5 triangles removed | reported | Refused: "Not manifold" | | | yes |
| Closed surface turned inside out | reported | Accepted, volume is negative | | | no |
| Two overlapping closed surfaces in one mesh | reported | Accepted, the overlap is counted twice | | | no |

## Trouble and fixes

| What happened | Cause | Fix |
|---|---|---|
| The program stopped on a leaky surface | Version 4 raises `ManifoldError` instead of only setting a status | Catch the error |
| Inside-out and self-crossing surfaces pass without a warning | The tool checks how triangles are connected, not where they lie | Check the sign of the volume and test for crossing triangles ourselves |

## What this means for the plan

- Works on triangle arrays in memory. We read and write the files ourselves.
- "Accepted by Manifold" does not mean the surface is clean. The geometry check needs its own test for crossing triangles and for direction.
- It refuses the Z-Anatomy humerus, which has 4 open edges. Repair, or fTetWild, must come first.
