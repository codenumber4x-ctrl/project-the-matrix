# PETSc

**Result:** works

## Tested

| Item | Value |
|---|---|
| Version really installed | 3.26.2 with Open MPI 5.0.11, Python 3.15.3; and 3.25.6 with MPICH 5.0.1, as brought by FEniCSx |
| Source | conda-forge, with petsc4py |
| Install size | 0.65 GB for 3.26.2 alone |
| Install time | 21 s, 100 MB downloaded |
| MPI | Open MPI refuses to run as root unless told so. MPICH needs nothing |
| Date | 27 December 2026 |

## How to repeat

The scripts are kept outside the repository during planning. They are named here so that they can be found or rewritten.

```bash
micromamba create -n petsc -c conda-forge petsc=3.26.2 petsc4py openmpi mpi4py numpy
micromamba activate petsc
python laplace.py
mpirun --allow-run-as-root -n 2 python laplace.py    # the option only for root with Open MPI
```

## Results

Laplace equation on a 200 x 200 grid with an exactly known answer (40,000 unknowns). Both versions gave the same errors.
Times are for 3.26.2.

| Check | Expected | Got | Error, 1 / 2 processes | Run time, 1 / 2 | Pass (limit) |
|---|---|---|---|---|---|
| MUMPS direct solver | known field | matches | 1.3e-13 / 1.1e-13 | 0.41 / 0.54 s | yes (1e-7) |
| Conjugate gradients with hypre | known field | matches in 6 / 7 rounds | 1.3e-11 / 5.7e-12 | 0.06 / 0.08 s | yes (1e-7) |
| Conjugate gradients with PETSc's own multigrid | known field | matches in 12 / 13 rounds | 1.6e-10 / 6.9e-11 | 0.10 / 0.12 s | yes (1e-7) |
| Newton solver, two equations | 1.931851652578 | 1.931851652578 | below 1e-12 | 4 rounds | yes (1e-10) |

## Trouble and fixes

| What happened | Cause | Fix |
|---|---|---|
| `mpirun` stopped: "attempt to run as root" | Open MPI safety rule | `--allow-run-as-root`, or set both `OMPI_ALLOW_RUN_AS_ROOT=1` and `OMPI_ALLOW_RUN_AS_ROOT_CONFIRM=1` |
| `mpi4py` missing | petsc4py does not bring it | List it ourselves |
| The installer chose Open MPI in one environment and MPICH in another | Both satisfy the packages | Always name the MPI in the environment file |

## What this means for the plan

- 3.26.2 works, but DOLFINx 0.11 needs 3.25. The shared environment must use 3.25.6 for now.
- MUMPS, SuperLU_DIST, hypre and UMFPACK are in both builds. CUDA, STRUMPACK and Pardiso MKL are not.
- Two processes did not make this small case faster. Do not start several processes for small models.
- Choose one MPI for the whole platform. MPICH was the easier one here, above all in containers that run as root.
