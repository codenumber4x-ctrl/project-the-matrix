# FEBio

**Result:** works with limits

It passed 34 of 37 checks. The three that failed matter: both speed-dependent options for
volume muscles have no effect, and named constants in a typed energy equation give wrong
stress. FEBio reported a normal finish in all three cases.

## Tested

| Item | Value |
|---|---|
| Version installed | 4.13.0, commit `32ae206ff`, as reported by the program |
| Source | GitHub, `febiosoftware/FEBio`, built with GCC 13.3 and CMake 3.28 as C++17, zlib on, MKL off |
| Install size | 96 MB build folder, of which 30 MB are libraries |
| Install time | 6.5 minutes using about 3 cores (17.5 minutes of processor time) |
| Optional solver | MKL 2025.3.1 from conda-forge, 688 MB environment, 27 s to recompile one FEBio library |
| Results viewer | ParaView 6.2.1 |
| Date | 27 December 2026 |

The machine was shared and overloaded, so run times are only a guide.

## How to repeat

Build. The linker flag is needed, see Trouble and fixes.

```
git clone https://github.com/febiosoftware/FEBio.git
git -C FEBio checkout 32ae206ff
cmake -S FEBio -B build -DCMAKE_BUILD_TYPE=Release -DUSE_MKL=OFF -DUSE_ZLIB=ON \
      -DCMAKE_EXE_LINKER_FLAGS=-fopenmp
cmake --build build -j3
```

The test scripts are kept outside the repository. They need only Python 3. Each writes a
`.feb` file, runs it, and compares the text log with a hand-derived answer. One run is:

```
export OMP_NUM_THREADS=1 OMP_WAIT_POLICY=passive
build/bin/febio4 -i model.feb -nosplash
```

Optional Pardiso solver, without rebuilding the rest. `$MKL` is the environment's folder:

```
micromamba create -n mkl -c conda-forge "mkl=2025" "mkl-include=2025"
for f in FEBio/NumCore/*.cpp; do g++ -w -O3 -DNDEBUG -fPIC -fopenmp -std=gnu++17 \
  -Dnumcore_EXPORTS -DMKL_ISS -DPARDISO -IFEBio -I$MKL/include -c $f; done
mkdir lib_mkl
g++ -shared -o lib_mkl/libnumcore.so *.o -fopenmp -L$MKL/lib -Wl,-rpath,$MKL/lib \
  -lmkl_intel_lp64 -lmkl_gnu_thread -lmkl_core build/lib/libfecore.so
LD_LIBRARY_PATH=lib_mkl build/bin/febio4 -i model.feb -nosplash
```

## Results

Errors are relative unless the expected value is 0. "Below 1e-11" means exact to rounding.

| Check | Expected | Got | Error | Run time | Pass |
|---|---|---|---|---|---|
| Neo-Hookean brick at stretch 1.5: stress | 4.88288 | 4.88288 | below 1e-11 (limit 1e-4) | 0.02 s | yes |
| Same: side stretch | 0.880175 | 0.880175 | below 1e-11 (limit 1e-4) | 0.02 s | yes |
| Same: end force | 3.7828 | 3.7828 | below 1e-11 (limit 1e-4) | 0.02 s | yes |
| Passive fibre, stretch 1.3: stress | 11.6883 | 11.6883 | below 1e-11 (limit 1e-4) | 0.02 s | yes |
| Passive fibre, shortened to 0.8: fibre carries nothing | -2.10677 | -2.10677 | below 1e-11 (limit 1e-4) | 0.02 s | yes |
| Fixed length 1.1, before activation: stress | 0.9862 | 0.9862 | below 1e-11 (limit 1e-4) | 0.01 s | yes |
| Fixed length 1.1, active: stress | 4.48271 | 4.48271 | below 1e-11 (limit 1e-4) | 0.01 s | yes |
| Active, no load: length | 0.800003 | 0.800003 | below 1e-11 (limit 1e-4) | 0.02 s | yes |
| Active, constant load: length | 0.860013 | 0.860013 | below 1e-11 (limit 1e-4) | 0.02 s | yes |
| Trans-iso Mooney-Rivlin, length-dependent contraction, stretch 0.9 | 2.21306 | 2.21306 | below 1e-11 (limit 1e-4) | 0.01 s | yes |
| Same, stretch 1.1 | 4.43041 | 4.43041 | below 1e-11 (limit 1e-4) | 0.01 s | yes |
| `muscle material`: active minus passive stress | 4.45527 | 4.45359 | 3.8e-4 (limit 5e-3) | 0.01 s | yes |
| `active fiber stress`: length curve | 2.98705 | 2.98705 | below 1e-11 (limit 1e-4) | 0.02 s | yes |
| `active fiber stress`: speed curve | -0.65702 | 2.98705 | 5.5 (limit 1e-4) | 0.02 s | **no** |
| `force-velocity-Estrada`: stress while shortening | 1.60685 | 2.21306 | 0.38 (limit 1e-3) | 0.03 s | **no** |
| `Hill` line muscle: fixed length, full force | 100 | 100 | 0 (limit 1e-4) | 0.02 s | yes |
| `Hill` line muscle: half top speed, length 0.9 | 16 | 16 | 0 (limit 1e-4) | 0.02 s | yes |
| Twitch at fixed length: peak stress | 3 | 3 | 0 (limit 1e-3) | 0.03 s | yes |
| Twitch: time of peak | 0.03 s | 0.03 s | 0 (limit one step) | 0.03 s | yes |
| Twitch: largest error in 100 steps | 0 | 4.8e-12 | 4.8e-12 (limit 1e-4) | 0.03 s | yes |
| Spindle, 576 bricks, one end free: volume ratio | 1 | 0.99846 | 1.5e-3 (limit 1e-2) | 5.6 s | yes |
| Same: left-over end force as part of fixed-length force | 0 | 7.5e-10 | 7.5e-10 (limit 1e-6) | 5.6 s | yes |
| Spindle, both ends fixed (37.27 N): forces balance | 0 | 0 | 0 (limit 1e-6) | 4.3 s | yes |
| Spindle: final length, 576 against 1536 bricks | 0.76861 | 0.76735 | 1.6e-3 (limit 2e-2) | 28 s | yes |
| Two pressed blocks, penalty contact: height | 1.90094 | 1.89992 | 5.4e-4 (limit 5e-3) | 0.12 s | yes |
| Same: worst brick stress | -0.5 | -0.50167 | 3.3e-3 (limit 2e-2) | 0.12 s | yes |
| Two pressed blocks, augmented contact: height | 1.90094 | 1.90092 | 1.0e-5 (limit 5e-3) | 0.19 s | yes |
| Same: worst brick stress | -0.5 | -0.50193 | 3.9e-3 (limit 2e-2) | 0.19 s | yes |
| Script: body force with an input value | 1.5 | 1.5 | 0 (limit 1e-6) | 0.03 s | yes |
| Script: pressure with an `if` | 3 | 3 | below 1e-11 (limit 1e-3) | 0.02 s | yes |
| Script: traction | 0.7 | 0.700001 | 8.7e-7 (limit 2e-2) | 0.02 s | yes |
| Script: displacement | 1.1 | 1.1 | 0 (limit 1e-6) | 0.02 s | yes |
| Script: displacement with a function and a loop | 1.1 | 1.1 | 0 (limit 1e-6) | 0.02 s | yes |
| Script: activation rise and fall as a load controller | 0 | 4.8e-12 | 4.8e-12 (limit 1e-6) | 0.02 s | yes |
| Material from a typed energy equation, numbers in the text | 13.4751 | 13.4751 | below 1e-11 (limit 1e-4) | 0.02 s | yes |
| Same equation, named constants from `add_param` | 13.4751 | 1.9e-309 | 1.0 (limit 1e-4) | 0.03 s | **no** |
| ParaView 6.2.1 reads VTK output: stress and node positions against FEBio's log | log values | same | 1.0e-6 (limit 1e-5) | 5.1 s to solve | yes |

The spindle has no exact answer, so its checks are balance, volume, and a finer mesh.

### Settings that let the spindle muscle finish

All runs use 576 bricks and an activation ramp from 0 to 1 in 1 s. The muscle shortens 23 %.

| First step | Automatic steps | Newton updates | Bulk stiffness | Outcome |
|---|---|---|---|---|
| 0.1 | off | full Newton | 1 MPa | stopped, negative jacobian |
| 0.05 | off | BFGS, 10 updates | 1 MPa | stopped |
| 0.05 | off | full Newton | 1 MPa | finished, 166 iterations |
| 0.02 | 25 retries, largest step 0.25 | full Newton | 1 MPa | finished, 80 iterations |
| 0.02 | same, FEBio's default tolerances | full Newton | 1 MPa | finished, 52 iterations, end position the same to 6 digits |
| 0.02 | same, default tolerances | BFGS, 10 updates | 1 MPa | finished, 125 cheaper iterations, similar time |
| 0.02 | same, default tolerances | full Newton | 100 MPa | finished, 185 iterations, about 10 times slower |

Start with: first step 0.02 of the ramp, 25 retries, `opt_iter` 12, smallest step 0.0001,
default tolerances, full Newton, and a bulk stiffness about 300 times `c1`.
For contact, `sliding-elastic` with `auto_penalty` 1 and `two_pass` 1 worked with penalty 10,
or with penalty 1 and `laugon` set to `AUGLAG`.

### Threads and solvers

Wall time on an overloaded machine, with `OMP_WAIT_POLICY=passive`:

| Model | Skyline, 1 thread | Skyline, 2 threads | Pardiso, 1 thread | Pardiso, 2 threads |
|---|---|---|---|---|
| 576 bricks, 166 iterations | 7.2 s | 8.8 s | 8.8 s | 11.2 s |
| 1536 bricks, 161 iterations | 31.2 s | 35.7 s | 27.2 s | 27.2 s |
| 10240 bricks, 8 iterations | 81.0 s | 84.3 s | 16.8 s | 17.0 s |

- Final lengths were the same to 8 digits for both solvers and both thread counts.
- Pardiso's matrix had 1.3 million entries against 32 million for Skyline at 10240 bricks.
- **The thread gain is not settled.** The machine had about twice as many busy tasks as
  cores. Repeat the largest case on a quiet machine.

### Which material suits a human muscle

| Option | Length effect | Speed effect | Use |
|---|---|---|---|
| `active fiber stress` with a passive solid | Any curve we type | Accepted, but ignored | Best start for a volume muscle |
| `muscle material` | Built-in curve, 0.4 to 1.6 of best length | None | Good second choice, few settings |
| `trans iso Mooney-Rivlin` with `active_contraction` | Calcium and length curve | None | A check on the first two |
| Same with `force-velocity-Estrada`, a heart model | Same | Accepted, but ignored | Do not use |
| `prescribed fiber active contraction` | Only through stretch | None | Tests, or force computed elsewhere |
| `Hill` spring between two points | Any curve | Works | Line muscle, simple level |

In all of them activation is a number that we set over time, by a curve, formula, or script.
None of them models the delay between nerve signal and activation. For a known signal the
delay can be typed as a formula. A tendon in series has to be modelled as its own part.

### What can be scripted without C++

| Item | Script allowed | Limits found |
|---|---|---|
| Body force, pressure, traction, load controller | Yes | `if`, local values, and maths functions work. Loops and own functions were refused in a load controller. The cause, automatic derivatives, applies to the others too |
| Displacement condition | Yes | Loops and own functions work |
| Material value, or whole material | **No** | Refused when reading the file |
| Material from an energy equation | Not a script, but a typed formula `W` works | Elastic only. No active stress, speed, or memory |

FEBio marks these scripts as experimental, and its user manual does not mention them.

## Trouble and fixes

| What happened | Cause | Fix |
|---|---|---|
| Build stopped at the last step: `undefined reference to GOMP_parallel`, no `febio4` made | With MKL off, FEBio links OpenMP to only two of its libraries | `-DCMAKE_EXE_LINKER_FLAGS=-fopenmp`. If already built, only the last link step is needed |
| Speed curve `stv` in `active fiber stress` changes nothing | `FEActiveFiberStress.cpp` sets the speed to 0 | None by input. Needs a source change or a C++ plugin |
| `force-velocity-Estrada` gives the fixed-length stress | From the source: the "previous" stretch is overwritten with the current one just before the stress is computed, so speed is always 0 | None by input. Needs a source change or a C++ plugin |
| Typed energy equation gives almost zero stress and still finishes | From the source: `add_param` stores a different data type than `FEGenericTransIsoHyperelastic.cpp` reads. `FEGenericHyperelastic.cpp` has the same line, not tested | Put the numbers into the equation text |
| MKL 2026.3 does not compile: `mkl_dcsrtrsv was not declared` | The function is not in that version | Pin `mkl=2025` |
| MKL environment did not solve | conda-forge has no package named `intel-openmp` | Leave it out and link `mkl_gnu_thread` |
| `The selected linear solver does not support the requested matrix format` | Skyline handles symmetric matrices only, and a non-symmetric one was requested for contact | Keep the matrix symmetric, or use Pardiso. The same model finished with Pardiso |
| A contact job that needs 0.5 s took over 100 s | The thread count was not set, so FEBio used all 4 cores on a busy machine | Always set `OMP_NUM_THREADS`, and `OMP_WAIT_POLICY=passive` on shared machines |
| Muscle stopped with "negative jacobian" | First step too large for the activation ramp | Automatic steps, see above |
| Reaction force read as 0 | `zero displacement` nodes log no reaction | Use `prescribed displacement` with value 0 where a force is needed |
| `invalid value for attribute "id"` | Load controllers must be numbered from 1 without gaps | Number them in order |
| `tag "script": invalid attribute "type"` | `type` is refused when the script has inputs inside it | Write `<script name="...">` |
| A type mistake in a script ended the program abruptly | Uncaught error in the script compiler | Check scripts before a long run |

## What this means for the plan

- **Speed dependence is a gap.** Volume muscles in FEBio 4.13 have correct length dependence
  but no working speed dependence. `Hill` line muscles have both. The volume muscle needs a
  C++ plugin or a fix sent to FEBio, and a test that fails if speed is ignored.
- **`Newtonian viscous solid` in an `uncoupled solid mixture`** gives the solver half of its true stiffness, so
  runs hardly settle. In a `solid mixture` with `beta` 0.5 it is right.
- **A normal finish is not proof.** Three wrong answers finished normally, so each material
  offered in the platform needs its own one-brick check.
- **File in:** `.feb` text. **Files out:** `.xplt`, VTK, and text logs.
- **ParaView 6.2.1 cannot open `.xplt`.** Use `<plotfile type="vtk">`, or write a converter.
- **VTK output limits:** one file per saved step, about 6 digits, and the resting shape plus a
  displacement field. Times are only in the file title, so we must write a small
  `.vtk.series` file. Contact pressure and gap were left out, so contact needs `.xplt` or a log.
- **Solver:** the built-in one is fine up to about 1500 bricks. Larger models and
  non-symmetric contact need Pardiso. The Intel licence allows use and redistribution of the
  unmodified binaries, but it is not open source. Pin MKL to 2025.
- **Packaging:** conda-forge has no package named `febio`, so building from source stands.
  Add the OpenMP linker flag to our recipe.
- **The FEBio tool page** says new equations need a C++ plugin. That holds for active or
  speed-dependent materials, but elastic ones can be typed as an energy formula. The page
  does not mention VTK output or the missing speed effect.
