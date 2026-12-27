# MFEM

**Result:** works

## Tested

| Item | Value |
|---|---|
| Version really installed | Python: `mfem` 4.10.0.3 from PyPI, Python 3.13.18. C++: 4.8 from conda-forge |
| Source | PyPI ready-built package; conda-forge |
| Install size | Python environment 632 MB, of which MFEM 270 MB. C++ environment with compiler about 1.2 GB |
| Install time | 8 s each |
| MPI | Python package: none, one process only. C++ package: MPICH 4.3.2, no extra option needed as root |
| Date | 27 December 2026 |

## How to repeat

The scripts are kept outside the repository during planning. They are named here so that they can be found or rewritten.

```bash
python3.13 -m venv mf && mf/bin/pip install --only-binary :all: mfem==4.10.0.3
mf/bin/python poisson.py result

micromamba create -n mfem -c conda-forge mfem=4.8 cxx-compiler make
micromamba activate mfem
mpicxx -O1 -std=c++17 poisson_mpi.cpp -o poisson_mpi -I$CONDA_PREFIX/include \
  -L$CONDA_PREFIX/lib -Wl,-rpath,$CONDA_PREFIX/lib -lmfem -lHYPRE -lmetis
mpirun -n 2 ./poisson_mpi
```

## Results

Poisson on a square with a known answer, 16 then 32 elements per side.

| Check | Expected | Got | Error | Run time | Pass (limit) |
|---|---|---|---|---|---|
| Python, degree 1 | order 2 | 1.999 | 1.900e-3 falling to 4.751e-4 | 0.06 s | yes (0.1) |
| Python, degree 2 | order 3 | 2.999 | 3.075e-5 falling to 3.847e-6 | 0.12 s | yes (0.1) |
| Python, without a stored matrix, degrees 1 and 2 | same as above | same errors | none seen | 0.1 s | yes (0.1) |
| C++, hypre solver, 1 process | same as above | same errors | none seen | not timed | yes (0.1) |
| C++, hypre solver, 2 processes | same as above | same errors | none seen | not timed | yes (0.1) |

## Trouble and fixes

| What happened | Cause | Fix |
|---|---|---|
| `import mfem.par` fails | The PyPI package has only the one-process version | Build PyMFEM from source with MPI, or write C++. We did not try the build |
| conda-forge has 4.8, we plan 4.10 | Package not updated | Build 4.10 ourselves for the large pack, or use 4.10 from PyPI for one process |

## What this means for the plan

- The tool page says equations are written in C++. They can be written in Python too, tested here with 4.10.
- The ready Python package has no MPI. For large runs C++ stays the choice.
- The conda-forge build has hypre and METIS only: no SUNDIALS, PETSc or MUMPS. GPU use needs our own build.
- Results open in ParaView through `ParaViewDataCollection` (checked with ParaView 6.2.1). It repeats shared points: 4096 points for a 32 x 32 mesh.
