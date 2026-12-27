# OpenUSD

**Result:** works

## Tested

| Item | Value |
|---|---|
| Version really installed | 26.08, Python 3.13 |
| Source | conda-forge |
| Install size | 274 MB |
| Install time | Part of the 40 s shared environment |
| Date | 27 December 2026 |

## How to repeat

Environment as in `opencascade.md`, then:

```
python inputs/openusd/scene.py OUTPUT_FOLDER
```

## Results

The scene is arm > bones and muscles, with a turning forearm and a muscle whose points move over 25 steps. The limit was an exact match.

| Check | Expected | Got | Error | Run time | Pass |
|---|---|---|---|---|---|
| Moving points, text file (usda) | equal at 25 steps | equal | 0 | 0.15 s, 1293 kB | yes |
| Moving points, binary file (usdc) | equal at 25 steps | equal | 0 | 0.02 s, 378 kB | yes |
| Triangles, part tree, metres, Z up | equal | equal | none | same run | yes |
| Density with its unit, and our own metadata | equal | equal | none | same run | yes |
| Forearm tip after turning 90 degrees | (0, -0.125, 0) m | equal | 3e-17 m | same run | yes |
| Position half way between two steps | average of the two | equal | 0 | same run | yes |
| Open the usdc file in ParaView 6.2.1 | opens | "No reader found" | | | no |

## Trouble and fixes

| What happened | Cause | Fix |
|---|---|---|
| ParaView did not open the scene | The conda-forge ParaView we used has no USD reader | Send ParaView VTU or VTKHDF files |

## What this means for the plan

- Suitable for scenes. Use usdc for moving meshes and usda for small files people read.
- Mesh points are stored in single precision, about 7 digits. Keep solver positions in HDF5.
- USD has no built-in unit per value. We attach units as metadata, and our own code must check them.
