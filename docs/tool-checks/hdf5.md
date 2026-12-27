# HDF5

**Result:** works

## Tested

| Item | Value |
|---|---|
| Version really installed | HDF5 2.3.1, h5py 3.16.0, Python 3.13 |
| Source | conda-forge |
| Install size | HDF5 15 MB, h5py 6 MB |
| Install time | Part of the 40 s shared environment |
| Date | 27 December 2026 |

## How to repeat

Environment as in `opencascade.md`, then:

```
python inputs/hdf5/series.py OUTPUT_FOLDER
pvpython inputs/common/paraview_open.py OUTPUT_FOLDER/series.vtkhdf
```

## Results

The data is 1250 moving points over 20 steps. The limit was an exact match.

| Check | Expected | Got | Error | Run time | Pass |
|---|---|---|---|---|---|
| Write 10 steps, close, open again, add 10 more, read | equal | equal | 0 | 0.7 s for all | yes |
| Second process reads while the first has the file open | 5 values | 5 values | 0 | same run | yes |
| VTKHDF file, one step added at a time, in ParaView 6.2.1 | 20 steps, 1250 points, 2496 triangles | the same | none | same run | yes |
| Surface area at the last step, calculated by ParaView | 0.0061997 m2 | 0.0062 m2 | equal as rounded | same run | yes |

## Trouble and fixes

| What happened | Cause | Fix |
|---|---|---|
| ParaView: "Cannot read the Offsets array", 0 cells | For a mesh whose triangles never change, the file listed a new part for every step | Store the counts once and set `PartOffsets` to 0 for every step. Only `PointOffsets` moves forward |

## What this means for the plan

- The VTKHDF layout works for moving meshes and stores the triangles only once.
- A wrong layout still writes without error, so each file type needs a test that opens it in ParaView.
- Parallel writing and network disks were not tested. This h5py is the build without MPI.
