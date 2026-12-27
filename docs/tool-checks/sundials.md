# SUNDIALS

**Result:** works

## Tested

| Item | Value |
|---|---|
| Version really installed | SUNDIALS 7.9.0, through `sundials4py` 7.9.0 and `scikit-sundae` 1.2.0, Python 3.13.18 |
| Source | PyPI, ready-built packages that contain the library |
| Install size | `sundials4py` 37 MB; `scikit-sundae` 66 MB |
| Install time | 7 s together with SciPy and the IPC Toolkit |
| MPI | Not used |
| Date | 27 December 2026 |

## How to repeat

The scripts are kept outside the repository during planning. They are named here so that they can be found or rewritten.

```bash
python3.13 -m venv ode && ode/bin/pip install sundials4py==7.9.0 scikit-sundae==1.2.0
ode/bin/python ode_checks.py
```

## Results

Muscle activation uses the Thelen (2003) rate: 10 ms to rise, 40 ms to fall, start 0.05.
The circuit is 1 kilo-ohm and 10 microfarad on 5 V. Pass limit: relative error below 1e-6.
Both packages gave the same digits. All five checks together took 0.01 s with `sundials4py` and
0.92 s with `scikit-sundae`, the latter including its first import.

| Check | Expected | Got | Error | Run time | Pass |
|---|---|---|---|---|---|
| Activation 50 ms after input on | 0.960610304 | 0.960610304 | 6e-10 | see above | yes |
| Event: activation reaches 0.5 | 6.087078 ms | 6.087078 ms | 2e-9 | | yes |
| Activation 100 ms after input off | 0.090053640 | 0.090053640 | 2e-9 | | yes |
| Circuit voltage at 30 ms | 4.751064658 V | 4.751064656 V | 4e-10 | | yes |
| Event: voltage reaches 2.5 V | 6.931472 ms | 6.931472 ms | 6e-11 | | yes |

## Trouble and fixes

| What happened | Cause | Fix |
|---|---|---|
| `from sundials4py import cvode` fails | The module is called `cvodes` | `from sundials4py import cvodes` |
| `sundials4py` is not on conda-forge | Not packaged there | Install from PyPI, also inside a conda environment |

## What this means for the plan

- The planned version 7.9.0 is available from Python with no build step, and events work.
- `scikit-sundae` needs far less code. `sundials4py` follows the C functions one to one, and also has ARKODE, IDAS and KINSOL.
- Suggestion: `scikit-sundae` for users' own equations, `sundials4py` where we need full control. The owner decides.
- No files are read or written. We must store the results ourselves.
