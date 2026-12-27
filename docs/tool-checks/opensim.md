# OpenSim

**Result:** works with limits

## Tested

| Item | Value |
|---|---|
| Version really installed | 4.6, Python 3.13.18. The conda build is commit 4e5ffda9c (27 March 2026), the PyPI build is commit 85aaf64 (22 June 2026) |
| Source | conda channel `opensim-org`, and PyPI |
| Install size | 0.74 GB as a conda environment; 218 MB for the PyPI package |
| Install time | 74 s (conda), 6 s (PyPI) |
| MPI | None |
| Model | arm26, public arm model from the OpenSim team. Licence CC BY 3.0 |
| Date | 27 December 2026 |

## How to repeat

The scripts are kept outside the repository during planning. They are named here so that they can be found or rewritten.

```bash
micromamba create -n opensim -c opensim-org -c conda-forge opensim=4.6
micromamba run -n opensim python elbow_flexors.py curve.csv
# or, giving the model file, which the PyPI package lacks:
python3.13 -m venv os && os/bin/pip install opensim==4.6
os/bin/python elbow_flexors.py curve.csv arm26.osim
```

## Results

Muscle parameters read from the model (Thelen 2003 muscle type, no pennation):

| Muscle | Largest fixed-length force | Best fibre length | Tendon slack length |
|---|---|---|---|
| Biceps, long head | 624.30 N | 0.1157 m | 0.2723 m |
| Biceps, short head | 435.56 N | 0.1321 m | 0.1923 m |
| Brachialis | 987.26 N | 0.0858 m | 0.0535 m |

All checks together took 0.03 s.

| Check | Expected | Got | Error | Run time | Pass (limit) |
|---|---|---|---|---|---|
| Parameters against the model file | equal | equal | 0 | see above | yes |
| Muscle force against the published fibre equation, worked out by us | equal | equal | 6e-9 of largest force | | yes (5e-3) |
| Muscle force against the published tendon equation | equal | equal | 6e-4 of largest force | | yes (5e-3) |
| Moment arm against change of muscle length, both biceps heads | equal | equal | 4e-12 m | | yes (1e-6 m) |
| Same, brachialis | equal | differs from 0 to 40 degrees | 1.5e-4 m, 1 % | | no (1e-6 m) |
| conda build against PyPI build | same curves | same curves | none seen | | yes |

Fixed-length force at full activation, shoulder at 0 degrees. This is our reference for our own muscle.

| Elbow angle | Biceps long (N) | Biceps short (N) | Brachialis (N) |
|---|---|---|---|
| 0 | 602.4 | 435.6 | 988.3 |
| 30 | 615.8 | 436.1 | 987.0 |
| 50 | 625.5 | 431.1 | 979.1 |
| 70 | 619.8 | 409.0 | 953.6 |
| 90 | 577.1 | 364.7 | 898.6 |
| 110 | 495.1 | 304.0 | 813.0 |
| 130 | 401.3 | 243.3 | 710.4 |

Computed from arm26 by the OpenSim Development Team (Reinbolt, Seth, Habib, Hamner), adapted from a model by Kate Holzbaur:
Holzbaur, Murray and Delp, Annals of Biomedical Engineering 33, 829 to 840, 2005.
[CC BY 3.0](https://creativecommons.org/licenses/by/3.0/). Only computed values are given; the model is not copied here.

## Trouble and fixes

| What happened | Cause | Fix |
|---|---|---|
| Brachialis moment arm does not match the slope of its length | It happens only at the angles where the muscle path wraps round the modelled bone surface. We did not find the exact cause | Compare forces and lengths. Allow 1 % on moment arms where a muscle wraps |
| `arm26.osim` not found with the PyPI package | Of the two, only the conda package contains this test model | Take the model from the conda package or the public opensim-models repository |
| Many "Couldn't find file ... .vtp" warnings | Bone pictures are not shipped with the test model | Harmless here. Set the log level to Error |
| `getKshapeActive` does not exist | The muscle settings are read with `get_KshapeActive` | Convert the muscle with `Thelen2003Muscle.safeDownCast` first |

## What this means for the plan

- Good as a test tool. Its `.osim` model files are XML, which can also be read as text.
- Two different builds are both called 4.6. Record the commit with every reference result.
- It is a Python library, not only a separate program. Keep it in its own environment.
- Our muscle must match the table above when given the same parameters and lengths.
- arm26 is CC BY 3.0: free to use with credit, also commercially. Keep the model out of the code repository.
