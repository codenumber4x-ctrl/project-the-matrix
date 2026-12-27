# FEniCSx (DOLFINx)

**Result:** works

## Tested

| Item | Value |
|---|---|
| Version really installed | DOLFINx 0.11.0, PETSc 3.25.6, Python 3.11.18, NumPy 2.4.6 |
| Source | conda-forge |
| Install size | 2.0 GB, including preCICE and all libraries |
| Install time | 27 s, 350 MB downloaded |
| MPI | MPICH 5.0.1. Running as root needed no extra option |
| Date | 27 December 2026 |

## How to repeat

The scripts are kept outside the repository during planning. They are named here so that they can be found or rewritten.

```bash
micromamba create -n fenics -c conda-forge fenics-dolfinx=0.11 pyprecice=3.4 mpich scipy
micromamba activate fenics
python heat_poisson.py result
mpirun -n 2 python heat_poisson.py result2
python write_vtkhdf.py result.vtkhdf
```

## Results

| Check | Expected | Got | Error | Run time | Pass (limit) |
|---|---|---|---|---|---|
| Poisson with known answer, linear elements, 16 then 32 per side | order 2 | 1.993 | 5.377e-3 falling to 1.350e-3 | 0.05 s | yes (0.1) |
| Same, quadratic elements | order 3 | 2.999 | 6.874e-5 falling to 8.601e-6 | 0.04 s | yes (0.1) |
| Heat in a bar at 1 s, 100 elements, 400 steps | exp(-0.987) sin(pi x) | matches | 1.7e-4 | 0.08 s | yes (1e-3) |
| Two processes against one | same numbers | all printed digits equal, up to 12 | none seen | under 1 s | yes |
| VTKHDF file opened in ParaView 6.2.1 | 289 points, 0 to 2 | 289 points, 0 to 2 | | | yes |

The first run takes about 3 s longer, because the equations are compiled and stored.

## Trouble and fixes

| What happened | Cause | Fix |
|---|---|---|
| ParaView 6.2.1 crashed (exit 139) on the `.xdmf` result. Its other XDMF reader gave 0 points | The result part of the file points to the mesh with an XML include. The same data without that include opens in both readers | Write VTKHDF (`dolfinx.io.vtkhdf`) or `.pvd` (`io.VTKFile`). Both opened |
| ParaView could not open the `.bp` file from `VTXWriter` | "No reader found" in the conda-forge ParaView | As above |
| PETSc 3.26 and preCICE 3.5 cannot be installed with DOLFINx 0.11 | DOLFINx 0.11 needs PETSc 3.25, preCICE 3.5 needs PETSc 3.26 | Pin PETSc 3.25 and preCICE 3.4. See [preCICE](precice.md) |
| SciPy missing | Not a requirement of the package | List it ourselves |

## What this means for the plan

- 0.12 is still not on conda-forge. Stay on 0.11 with PETSc 3.25.6 and preCICE 3.4.0, and move all three together.
- Name MPICH in the environment file. Otherwise the installer may choose Open MPI.
- Use VTKHDF for results. It is one HDF5 file and ParaView opens it. Do not use XDMF.
- Equations are compiled when a program first runs, so a C compiler must be shipped with it.
- MUMPS, SuperLU_DIST, hypre and UMFPACK are in the package. There is no CUDA in the build we got.
