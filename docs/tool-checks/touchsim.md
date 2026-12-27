# TouchSim

**Result:** works

## Tested

| Item | Value |
|---|---|
| Version really installed | 0.1.2, commit c67860f6334728d088b1a5a8de91c058c10368eb, with NumPy 2.5.5, SciPy 1.18.1, Numba 0.68.1 |
| Source | GitHub. The project has no release tags |
| Date | 27 December 2026 |

## How to repeat

```bash
git clone https://github.com/hsaal/touchsim && cd touchsim
git checkout c67860f6334728d088b1a5a8de91c058c10368eb
python3 -m venv ../ts && ../ts/bin/pip install . pytest
../ts/bin/python -m pytest
```

## Results

| Check | Expected | Got | Pass |
|---|---|---|---|
| Its own tests | all pass | 55 of 55 | yes |
| 200 Hz, 20 µm, 0.5 s | PC fires once per cycle: 100. SA1 and RA stay silent | 100, 0, 0 | yes |
| Press of 0.5 mm for 0.5 s | SA1 fires most | SA1 6, RA 4, PC 2 spikes | yes |
| 20 Hz, 0.1 mm, 0.5 s | all three answer | SA1 8, RA 9, PC 11 | yes |
| Whole fingertip, 951 fibres | runs on a laptop | 0.15 s | yes |

Spike counts come from fibres of one kind each, without noise.

## Trouble and fixes

None met.

## What this means for the plan

- Small and fast enough to run beside any study.
- Skin stress, its moving part, and the nerve part are separate steps in the code. FEBio's
  stress can therefore replace the first two. This link is not tried yet.
- It works at 5 000 samples per second, so solver output must be filled in between steps.
