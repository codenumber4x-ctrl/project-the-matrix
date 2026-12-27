# Optiland

**Result:** works

## Tested

| Item | Value |
|---|---|
| Version really installed | 0.7.1, with NumPy 2.5.5, Numba 0.68.1, Python 3.13.18 |
| Source | PyPI, ready-built package |
| Install size | 1124 MB for the whole Python environment, because it also installs VTK 9.7.3, pandas and Numba |
| Install time | 11 s, download partly cached |
| Date | 27 December 2026 |

## How to repeat

```bash
python3.13 -m venv opt && opt/bin/pip install optiland==0.7.1
opt/bin/python inputs/optiland/check_lens.py
```

## Results

Lens with both radii 50 mm, glass index 1.5, 2 mm opening for the spot checks. The whole script takes 5 s;
the first ever run took 36 s.

| Check | Expected | Got | Error | Run time | Pass |
|---|---|---|---|---|---|
| Focal length, thin lens, lensmaker's formula | 50.000000 mm | 50.000000 mm | under 1e-15 (limit 1e-6) | under 0.5 s for all | yes |
| Focal length, 5 mm thick lens | 50.847458 mm | 50.847458 mm | 0 (limit 1e-6) | same | yes |
| Spot, largest radius 1 mm behind focus, against our own exact ray | 0.020293 mm | 0.020293 mm | 2e-14 (limit 1e-4) | same | yes |
| Same, against the simple cone formula | 0.019667 mm | 0.020293 mm | 3.2 % (limit 5 %) | same | yes |
| Spot, mean-square radius, simple cone formula | 0.013906 mm | 0.014444 mm | 3.9 % (limit 5 %) | same | yes |

The simple cone formula ignores the lens's own blur, which explains the 3 to 4 %.

## Trouble and fixes

| What happened | Cause | Fix |
|---|---|---|
| Warnings that `add_surface`, `add_field`, `add_wavelength` and `set_field_type` go away in 0.8.0 | The interface is changing | Use `optic.surfaces.add`, `optic.fields.add`, `optic.wavelengths.add`, `optic.fields.set_type` |
| First run took 36 s | Not studied. Probably code compiled and stored on first use | Later runs take 5 s |

## What this means for the plan

- Installs its own VTK from PyPI (9.7.3 here, while our ParaView uses 9.7.2). Two VTKs in one
  environment can clash, so give Optiland its own environment and process.
- Pin 0.7.1. Code written with the older names stops working in 0.8.0.
- Lengths are in millimetres and wavelengths in micrometres. Convert to our SI units at the border.
- Results come back as numbers and arrays. We tested no file format.
- Not tested: real glass catalogues, colour blur, off-axis points, and the optional GPU use.
