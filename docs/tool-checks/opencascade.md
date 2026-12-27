# Open CASCADE

**Result:** works

## Tested

| Item | Value |
|---|---|
| Version really installed | Library 8.0.1, Python binding pythonocc-core 8.0.1.2, Python 3.13 |
| Source | conda-forge |
| Install size | Library 102 MB, Python binding 358 MB |
| Install time | 40 s for one environment holding all the geometry tools (2.4 GB) |
| Date | 27 December 2026 |

## How to repeat

```
micromamba create -n geometry -c conda-forge python=3.13 pythonocc-core=8.0 netgen=6.2 gmsh=4.15.2 \
  python-gmsh=4.15.2 openusd=26.08 h5py hdf5=2.3 meshio pytetwild=0.4.2 trimesh numpy scipy
micromamba run -n geometry pip install --no-deps manifold3d==4.0.0
micromamba run -n geometry python inputs/opencascade/cad_part.py OUTPUT_FOLDER
```

## Results

The part is a 60 x 40 x 10 mm plate with a hole of radius 8 mm. The volume limit was 1e-6.

| Check | Expected | Got | Error | Run time | Pass |
|---|---|---|---|---|---|
| Volume after writing and reading STEP | 21989.3807 mm3 | 21989.3807 mm3 | 3e-15 | 0.05 s | yes |
| Area after writing and reading STEP | 6900.5310 mm2 | 6900.5310 mm2 | 5e-15 | same run | yes |
| Faces, and shape is valid | 7, valid | 7, valid | none | same run | yes |
| Seven named faces survive STEP, each on the face with the same area | 7 names | 7 names | none | same run | yes |
| Block with a sphere inside, sharing one face, in memory | 7 different faces | 7 | none | under 1 s | yes |
| The same shape after STEP | 7 different faces | 8 | The shared face became two | under 1 s | no |
| The same shape after the tool's own BREP file | 7 different faces | 7 | none | under 1 s | yes |

## Trouble and fixes

| What happened | Cause | Fix |
|---|---|---|
| Face names were silently missing from the STEP file | Face names are off by default, and the setting `write.stepcaf.subshapes.name` does not exist until a STEPCAF writer has been made. Setting it earlier returns False and does nothing | Make the writer first, then set it, and check the return value is True. Do the same for the reader with `read.stepcaf.subshapes.name` |
| A face shared by two solids becomes two separate faces in STEP | Seen with AP214 and AP242. Turning on `write.step.nonmanifold` lost the solids (0 solids read back) | Join the solids again after reading (see `netgen.md` and `gmsh.md`), or keep BREP files inside a project |
| Library 8.0.1 was installed, not 8.0.2 | The Python binding fixes the library version | Accept it, or use the library from C++ |

## What this means for the plan

- Reads and writes STEP and BREP. Volume, area, and face names are kept.
- After every STEP import with more than one solid, join touching solids before meshing. Otherwise neighbouring tissues are not connected.
- Test the return value of every Open CASCADE setting.
