# IPC Toolkit

**Result:** works

## Tested

| Item | Value |
|---|---|
| Version really installed | `ipctk` 1.6.2, Python 3.13.18, NumPy 2.5.5 |
| Source | PyPI, ready-built package |
| Install size | 7 MB |
| Install time | 7 s together with SciPy and the SUNDIALS packages |
| MPI | Not used |
| Date | 27 December 2026 |

## How to repeat

The scripts are kept outside the repository during planning. They are named here so that they can be found or rewritten.

```bash
python3.13 -m venv ipc && ipc/bin/pip install ipctk==1.6.2 numpy scipy
ipc/bin/python contact_checks.py
```

## Results

Two unit cubes, the upper one turned 45 degrees, with a gap of 0.05. All checks together took 0.45 s.

| Check | Expected | Got | Error | Run time | Pass (limit) |
|---|---|---|---|---|---|
| Point to triangle, squared distance | 0.09 | 0.09 | 0 | see above | yes (1e-9) |
| Edge to edge, squared distance | 0.0625 | 0.0625 | 0 | | yes (1e-9) |
| Barrier value and slope | 0.77979, -4.32944 | same | 0 | | yes (1e-9) |
| Cubes, smallest squared distance | 0.0025 | 0.0025 | 2e-15 | | yes (1e-9) |
| Touching at the start | no | no | | | yes |
| Upper cube moved down 0.2: is the step safe | no | no | | | yes |
| Largest safe part of that step | just below 0.25 | 0.249496 | 0.2 % on the safe side | | yes (0.20 to 0.25) |
| Force on upper cube against change of energy | -0.0562827 | -0.0562827 | 2e-11 | | yes (1e-5) |
| Forces on both cubes add up to zero | 0 | 5e-18 | | | yes |

## Trouble and fixes

| What happened | Cause | Fix |
|---|---|---|
| Nothing failed | | Note that all distances are squared. Take the root before showing one |

## What this means for the plan

- Very light, and ready as a second opinion: it can check that a result from another solver has no overlaps.
- We used it on arrays of points and triangles. Mesh files must be read by something else.
- It is not on conda-forge under this name. Install from PyPI.
- Friction was not tested here.
