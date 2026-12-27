# PFFDTD

**Result:** works with limits

## Tested

| Item | Value |
|---|---|
| Version really installed | commit aa319f6c86517cb95aabfae8656277da62c3ead5 (25 July 2021), still the newest on the main branch |
| Source | GitHub source, C part compiled with GCC 14.4.0 |
| Used with | Python 3.13.18, NumPy 2.5.5, SciPy 1.18.1, h5py 3.16.0, HDF5 2.3.1, Numba 0.68.1 from conda-forge |
| Install size | 1146 MB for the environment including the compiler; the two programs are tiny |
| Install time | 23 s for the environment, 3 s to compile |
| Date | 27 December 2026 |

## How to repeat

```bash
micromamba create -n pffdtd -c conda-forge python=3.13 numpy scipy h5py hdf5 numba \
    matplotlib-base tqdm psutil memory_profiler resampy gcc_linux-64=14 make
micromamba activate pffdtd
git clone https://github.com/bsxfun/pffdtd
git -C pffdtd checkout aa319f6c86517cb95aabfae8656277da62c3ead5
make -C pffdtd/c_cuda cpu CC=$CC HDF5_INC=$CONDA_PREFIX/include \
    HDF5_LIB="$CONDA_PREFIX/lib -Wl,-rpath,$CONDA_PREFIX/lib"

export PYTHONPATH=$PWD/pffdtd/python MPLBACKEND=Agg OMP_NUM_THREADS=1
IN=inputs/pffdtd
python $IN/make_box_json.py box.json 2.4 1.7 1.3
python $IN/compat.py $IN/run_setup.py box.json out
(cd out && ../pffdtd/c_cuda/fdtd_main_cpu_double.x > /dev/null)   # keep the > /dev/null
python $IN/check_modes.py out 2.4 1.7 1.3
python $IN/compat.py pffdtd/python/fdtd/process_outputs.py --data_dir out --save_wav
```

## Results

Rigid box, grid step 0.1 m, 4 s of sound, 23,802 steps, one thread. Expected values are
`f = c/2 sqrt((l/Lx)^2 + (m/Ly)^2 + (n/Lz)^2)` with c = 343.2 m/s. Limit chosen: 1 %.

| Check | Expected | Got | Error | Run time | Pass |
|---|---|---|---|---|---|
| Box 2.4 x 1.7 x 1.3 m, resonance 1 | 71.500 Hz | 71.467 Hz | -0.05 % | 33 s | yes |
| Resonance 2 | 100.941 Hz | 100.841 Hz | -0.10 % | same run | yes |
| Resonance 3 | 123.699 Hz | 123.637 Hz | -0.05 % | same run | yes |
| Resonance 4 | 132.000 Hz | 131.794 Hz | -0.16 % | same run | yes |
| Resonance 5 | 143.000 Hz | 142.731 Hz | -0.19 % | same run | yes |
| Resonance 6 | 150.121 Hz | 149.965 Hz | -0.10 % | same run | yes |
| Same box, single precision program | six values above | same | at most 0.19 % | 20 s | yes |
| Box 2.43 x 1.74 x 1.26 m, sizes that do not fit the grid | six exact values | off by 1.1 to 3.2 % | worst 3.2 % | 14 s | no |

Run times include heavy text output and vary with machine load. In one run the sound
calculation itself took 0.8 s of 28 s; the rest was mostly printing. The GPU program was not built or run.

## Trouble and fixes

| What happened | Cause | Fix |
|---|---|---|
| `module 'numpy' has no attribute 'float'` when starting | 2021 code uses `np.float`, `np.float_` and `np.bool8`, since removed from NumPy | `compat.py` puts the names back before starting, with no change to their source |
| `BufferError: cannot close exported pointers exist` during setup | The code closes shared memory while a NumPy array still looks at it. It also fails on Python 3.9 with NumPy 1.22.4, so an older Python is no cure | `compat.py` ignores this one error |
| One 4-second test run wrote a 5.3 GB log | The C program prints progress all the time | Send its text output to `/dev/null`, or remove the printing |
| Box sizes off the grid gave wrong resonances | Walls move to the grid. The off-grid box gave exactly the resonances of a 2.4 x 1.7 x 1.3 m box | Choose the grid step to fit the walls, or refine it |
| Sound speed is wrong at any temperature but 20 C: 242.7 m/s at 10 C (really about 337), and zero at 0 C, which stops the setup | `sim_consts.py` computes `343.2*sqrt(Tc/20)` with Tc in Celsius instead of absolute temperature | Always pass `Tc=20`, or correct that line in our copy |
| Our first checks were misleading | A wide search window picked a stronger neighbour, and a Hann window's side lobes looked like resonances | The script now uses a Blackman-Harris window and compares with every real peak |

## What this means for the plan

- **Input:** one JSON file, not a mesh file.
  `mats_hash` holds, per material name: `pts` (corner list in metres), `tris` (three corner
  numbers, from 0), `sides` (0 rigid, 1 back, 2 front, 3 both) and `color` (0 to 255).
  `sources` and `receivers` are lists of `name` and `xyz`. The material `_RIGID` is a fully
  reflecting wall and must use side 0. At least four triangles are needed. Their exporter is
  for SketchUp only, so we write our own; ours for a box is about 20 lines.
- Other wall materials need an HDF5 file with a `DEF` table of three numbers per row.
- **Between setup and solver:** five HDF5 files. The C program takes no options and reads them
  from the folder it is started in.
- **Output:** `sim_outs.h5` with `u_out`, eight channels per receiver, which must be weighted
  with `out_alpha` from `comms_out.h5`. Their post-processing script does this and writes
  HDF5 and 48 kHz WAV files. It ran here, but we did not check the WAV content.
- The project has had no change since 2021. Plan to keep our own patched copy with the four fixes above.
- Compile needs only a C compiler, make and HDF5. HDF5 2.3.1 works.
- Mayavi and Polyscope in its requirements are only for drawing and can be left out.
