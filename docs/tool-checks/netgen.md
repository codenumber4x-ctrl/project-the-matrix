# Netgen

**Result:** works with limits

## Tested

| Item | Value |
|---|---|
| Version really installed | 6.2.2602, Python 3.13 |
| Source | conda-forge |
| Install size | 18 MB |
| Install time | Part of the 40 s shared environment |
| Date | 27 December 2026 |

## How to repeat

Environment and `plate.step` as in `opencascade.md`, then:

```
python inputs/netgen/mesh_step.py plate.step plate_netgen.vtu 4
python inputs/netgen/mesh_step.py plate.step plate_netgen_fine.vtu 2
python inputs/common/two_materials.py OUTPUT_FOLDER netgen netgen_step
```

## Results

Limits: no inverted elements, smallest quality above 0.1 (1 is a regular tetrahedron), volume error under 1 %.

| Check | Tetrahedra | Smallest quality | Inverted | Volume error | Run time | Pass |
|---|---|---|---|---|---|---|
| CAD plate, 4 mm | 2115 | 0.60 | 0 | 0.29 % | 0.2 s | yes |
| CAD plate, 2 mm | 14659 | 0.59 | 0 | 0.07 % | 4.0 s | yes |

Two materials, a muscle inside a skin block:

| Check | Shared faces | Double points | Smallest quality | Muscle volume error | Run time | Pass |
|---|---|---|---|---|---|---|
| From triangle surfaces | 760, exactly the input triangles | 0 | 0.07 | 0.00 % | 1.2 s | no, quality below 0.1 |
| From STEP, as read | 0, not connected | 22 | 0.43 | -3.4 % | 0.8 s | no |
| From STEP, after `Glue` | 586, closed | 0 | 0.50 | -3.4 % | 1.4 s | interface yes, volume no |

The 3.4 % volume error comes from 6 mm flat elements on a curved muscle of 9 mm radius. The numbers 1 to 7 of the CAD faces are kept on the mesh. ParaView opened the plate and the triangle-surface two-material mesh.

## Trouble and fixes

| What happened | Cause | Fix |
|---|---|---|
| All elements looked inverted | Netgen numbers the four points the other way round from VTK | Swap the first two points |
| Muscle and skin were not connected, with no warning | STEP does not keep the shared face | `OCCGeometry(Glue(list(geo.shape.solids)))` before meshing |
| Poor elements near the muscle tips | From triangles, Netgen keeps the given triangles exactly, including thin ones | Remesh the surface first, or use fTetWild |

## What this means for the plan

- Good for CAD parts. Always glue touching solids first, then count shared faces.
- Element size must follow curvature for muscles, not only a largest size.
- It keeps a given surface exactly, which is useful when an interface must not move.
