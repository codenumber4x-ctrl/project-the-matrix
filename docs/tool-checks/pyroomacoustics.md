# Pyroomacoustics

**Result:** works with limits

## Tested

| Item | Value |
|---|---|
| Version really installed | 0.11.1, with NumPy 2.5.5, SciPy 1.18.1, Python 3.13.18 |
| Source | PyPI, ready-built package |
| Install size | 181 MB for the whole Python environment, including NumPy and SciPy |
| Install time | 2 s, download partly cached |
| Date | 27 December 2026 |

## How to repeat

```bash
python3.13 -m venv room && room/bin/pip install pyroomacoustics==0.11.1
mkdir out
OMP_NUM_THREADS=1 room/bin/python inputs/pyroomacoustics/check_room.py out
```

The script ends with exit code 1, because two of the checks below fail.

## Results

Box of 6 x 5 x 3 m, sound speed 343 m/s, no air absorption. `a` is the share of sound energy
each wall absorbs. The whole script takes about 4 s.

| Check | Expected | Got | Error | Run time | Pass |
|---|---|---|---|---|---|
| Direct sound and six first reflections, arrival times at 48 kHz | mirror-image distances | same | at most 0.41 sample (limit 1) | under 0.1 s | yes |
| Decay time, rays with 50 % scattering, a = 0.1 | Eyring 1.092 s | 1.115 s | 2.1 % (limit 10 %) | 0.6 s | yes |
| Decay time, rays with 50 % scattering, a = 0.3 | Eyring 0.323 s | 0.343 s | 6.3 % (limit 10 %) | 0.2 s | yes |
| Decay time, image sources only, order 60, a = 0.1 | Eyring 1.092 s | 1.215 s | 11.3 % (limit 10 %) | 0.1 s | no |
| Decay time, image sources only, order 30, a = 0.3 | Eyring 0.323 s | 0.410 s | 27.1 % (limit 10 %) | under 0.1 s | no |
| Image sources, order 100, a = 0.1, against our own image sum | 1.350 s | 1.408 s | 4.3 % (limit 5 %) | 0.8 s | yes |
| Image sources, order 50, a = 0.3, against our own image sum | 0.405 s | 0.414 s | 2.1 % (limit 5 %) | 0.1 s | yes |
| 32-bit float WAV written by SciPy and read back | identical | identical | 0 | under 0.1 s | yes |
| 16-bit WAV written by the library and read back | same signal | same | 0.000015 (limit 0.000031) | under 0.1 s | yes |

Sabine's formula gives 1.151 s and 0.384 s for the same two rooms. The ray results lie 3 % and
11 % below it.

## Trouble and fixes

| What happened | Cause | Fix |
|---|---|---|
| Image source decay times miss Eyring's formula by 11 % and 27 % | The formula assumes sound evenly spread in all directions. Mirror reflections in an empty box do not spread it. Our own separate image sum gives the same long decay, so the library is right about its own model | Compare with Eyring only when walls scatter and rays are used |
| Decay time changes with the image order: 1.215 s at order 60, 1.408 s at order 100 (a = 0.1) | At order 60 the last reflections are cut off while they still matter | Raise the order until the decay time stops changing |
| Ray results change between runs: 1.093 s, then 1.115 s | Rays are random, and setting NumPy's random seed did not fix them | Use a tolerance in tests, not exact values |

## What this means for the plan

- Works under Python 3.13 and NumPy 2.5 with no compiler.
- Output is a NumPy array per source and microphone, or WAV. The library adds a fixed delay
  (`frac_delay_length` // 2 samples, 40 here) that we must remove before joining other results.
- Direct sound had a size near 1/distance, not 1/(4 pi distance). Settle the scale before
  joining with PFFDTD, whose source comments use 1/(4 pi distance).
- Validate rooms with rays and scattering, not image sources alone.
- Only a box room was tested. Rooms from meshes, moving sources and microphone arrays were not.
- The ray method sits behind `ray_tracing=True`; the decay-time function is in the
  `experimental` part of the library, so its name may change. Pin the version.
- Steam Audio, the listed alternative: only looked up, not run. No package named `steamaudio`,
  `steam-audio` or `pysteamaudio` is on PyPI, and none is on conda-forge. The packages called
  `phonon` there are other projects, although Steam Audio's own library uses that name: do not
  install them by mistake. Its source is on GitHub with newest tag v4.8.1. We did not check
  ready-built downloads there, because our network refuses them.
