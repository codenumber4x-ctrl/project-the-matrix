# PyMC

**Result:** works

## Tested

| Item | Value |
|---|---|
| Version really installed | 6.5.1, with PyTensor 3.4.1, ArviZ 1.4.0, Numba 0.68.1, NumPy 2.5.5, Python 3.13.18 |
| Source | PyPI, ready-built packages |
| Install size | 521 MB for the whole Python environment, including h5netcdf and h5py |
| Install time | 6 s, download partly cached |
| Date | 27 December 2026 |

## How to repeat

```bash
python3.13 -m venv pm && pm/bin/pip install pymc==6.5.1 h5netcdf h5py
OMP_NUM_THREADS=1 pm/bin/python inputs/pymc/fit_activation.py out
PYTENSOR_FLAGS=cxx= pm/bin/python inputs/pymc/fit_activation.py out    # without a C++ compiler
```

## Results

We made a muscle activation curve with the published equation of Thelen (2003), added random
noise of 0.02, and asked PyMC for the rise time, the decay time and the noise. 121 points,
2 chains of 500 + 500 steps, one core.

Because one noisy data set can mislead, the pass rule is agreement with a separate answer:
the same probability summed on a fine grid with plain NumPy. Limit: the two means differ by
less than 0.2 of the uncertainty.

| Check | Expected (grid) | Got (PyMC) | Error | Run time | Pass |
|---|---|---|---|---|---|
| Rise time | 0.01575 s | 0.01577 s | 0.07 of the uncertainty | 8 to 22 s | yes |
| Decay time | 0.05984 s | 0.05984 s | 0.01 | same run | yes |
| Noise | 0.01732 | 0.01731 | 0.00 | same run | yes |
| Chains agree (R-hat) | below 1.02 | at most 1.005 | | same run | yes |
| Our time stepping against SciPy's | 0 | 0.0004 | far below the noise | under 1 s after the first run | yes |

Our first pass rule was that each true value lies inside its 95 % interval. That failed for two of three:

| Value | True | PyMC 95 % interval | Inside |
|---|---|---|---|
| Rise time | 0.015 s | 0.01518 to 0.01638 s | no |
| Decay time | 0.060 s | 0.05853 to 0.06115 s | yes |
| Noise | 0.02 | 0.01534 to 0.01985 | no |

We kept this data set instead of picking a luckier one. The noise really drawn had a spread of
0.0172, so the fit is right about the data it saw. To test the intervals themselves, we drew
200 fresh noise sets and used the grid method: the true value was inside 186, 191 and 193
times, close to the expected 190. This repeat used the grid, not PyMC.

## Trouble and fixes

| What happened | Cause | Fix |
|---|---|---|
| Two true values just outside their intervals | An unlucky noise draw, see above | Test against a separate answer, and over many data sets |
| Saving the result: `none of the suitable backend libraries (netCDF4, h5netcdf) are installed` | PyMC does not install a NetCDF writer. `h5netcdf` alone then asks for `h5py` | Install both `h5netcdf` and `h5py` |
| First start slow: 9 s to import and 22 s to fit, then 2 s and 8 s | Python and Numba prepare and store files on first use | Nothing to fix; allow for it in time limits |

## What this means for the plan

- No C++ compiler is needed: PyTensor now runs through Numba. With the compiler switched off
  the result was the same, plus one warning.
- Saves fits as NetCDF, which is HDF5 inside, so it fits our file plans.
- The model must be written in PyTensor's own functions to be this fast. Fitting our real
  solvers needs a simplified model or a sampler that only needs values; not tested here.
- Use at least 4 chains in real work. PyMC itself warns about 2.
- Tests of fitted values must allow for the 1 in 20 misses that a 95 % interval promises.
