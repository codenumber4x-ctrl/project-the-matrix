# Gmsh

**Result:** works with limits

## Tested

| Item | Value |
|---|---|
| Version really installed | 4.15.2, Python 3.13 |
| Source | conda-forge, packages gmsh and python-gmsh |
| Install size | 36 MB |
| Install time | Part of the 40 s shared environment |
| Date | 27 December 2026 |

## How to repeat

Environment and `plate.step` as in `opencascade.md`, then:

```
python inputs/gmsh/mesh_step.py plate.step plate_gmsh.vtu 4
python inputs/gmsh/mesh_step.py plate.step plate_gmsh_fine.vtu 2
python inputs/common/two_materials.py OUTPUT_FOLDER gmsh gmsh_step
```

## Results

Limits: no inverted elements, smallest quality above 0.1 (1 is a regular tetrahedron), volume error under 1 %.

| Check | Tetrahedra | Smallest quality | Inverted | Volume error | Run time | Pass |
|---|---|---|---|---|---|---|
| CAD plate, 4 mm | 2394 | 0.29 | 0 | 0.17 % | 0.1 s | yes |
| CAD plate, 2 mm | 14094 | 0.38 | 0 | 0.07 % | 0.4 s | yes |

Two materials, a muscle inside a skin block:

| Check | Shared faces | Double points | Smallest quality | Muscle volume error | Run time | Pass |
|---|---|---|---|---|---|---|
| From triangle surfaces | 760, exactly the input triangles | 0 | 0.03 | 0.00 % | 0.1 s | no, quality below 0.1 |
| From STEP, as read | 0, not connected | 27 | 0.35 | -3.1 % | 0.2 s | no |
| From STEP, after `fragment` | 618, closed | 0 | 0.35 | -3.2 % | 0.2 s | interface yes, volume no |

The 3 % volume error comes from the coarse 6 mm elements. ParaView opened the plate and the triangle-surface two-material mesh.

## Trouble and fixes

| What happened | Cause | Fix |
|---|---|---|
| Muscle and skin were not connected, with no warning | STEP does not keep the shared face | Call `gmsh.model.occ.fragment` before meshing |
| `fragment` printed warnings such as `BOPAlgo_AlertIntersectionOfPairOfShapesFailed` | Not found. The resulting mesh passed the interface check | Always count shared faces afterwards instead of trusting the call |
| "2 ill-shaped tets are still in the mesh" | From triangles, the given surface is kept exactly, including thin triangles at the muscle tips | Remesh the surface first, or use fTetWild |

## What this means for the plan

- Fastest of the three meshers here, with lower smallest quality than Netgen on the CAD part.
- 4.15.2 is available as a package, so the planned version stands. Version 5 was not tried.
