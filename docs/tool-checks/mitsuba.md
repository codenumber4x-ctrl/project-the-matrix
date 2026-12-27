# Mitsuba 3

**Result:** works with limits

## Tested

| Item | Value |
|---|---|
| Version really installed | 3.10.0, with Dr.Jit 1.6.0, NumPy 2.5.5, Python 3.13.18 |
| Source | PyPI, ready-built package |
| Install size | 286 MB for the whole Python environment |
| Install time | 3 s, download partly cached |
| Variants tried | `scalar_rgb` and `llvm_ad_rgb`, on one CPU core |
| Meshes from | VTK 9.7.2 (ParaView 6.2.1) |
| Date | 27 December 2026 |

## How to repeat

```bash
python3.13 -m venv mi && mi/bin/pip install mitsuba==3.10.0 numpy
IN=inputs/mitsuba; mkdir out
pvpython $IN/make_meshes.py out
python3 $IN/clean_ply.py out/ball_binary.ply out/clean_binary.ply
python3 $IN/clean_ply.py out/ball_ascii.ply out/clean_ascii.ply
mi/bin/python $IN/check_light.py out scalar_rgb
mi/bin/python $IN/check_light.py out llvm_ad_rgb     # needs an LLVM library, see below
```

If LLVM is not in the system folder, set
`DRJIT_LIBLLVM_PATH` to it, for example `$CONDA_PREFIX/lib/libLLVM.so.21.1`.

## Results

Two values in one cell are for scalar and llvm. Both scripts together take under 10 s.

| Check | Expected | Got | Error | Run time | Pass |
|---|---|---|---|---|---|
| White ball in even light must vanish, centre mean, 64 samples | 1 | 1.0082, 0.9965 | 0.8 %, 0.4 % (limit 1 %) | 0.10 s, 0.02 s | yes |
| Same picture, worst single pixel, 64 samples | 1 | 1.114, 0.885 | 11 % (limit 1 %) | same | no, limit was unfair |
| Same picture, noise ratio of 64 to 1024 samples | 4 | 3.97, 3.92 | 0.9 %, 2.1 % (limit 10 %) | under 1 s | yes |
| Grey ball, reflectance 0.5 | 0.5 | 0.5041, 0.4982 | 0.8 %, 0.4 % (limit 1 %) | 0.10 s, 0.02 s | yes |
| Floor under a point light, `rho I / (pi h^2)` | 0.477465 | 0.477445, 0.477444 | 0.004 % (limit 0.1 %) | under 0.1 s | yes |
| VTK ball, 1922 points, 3840 triangles, OBJ as written | picture area of an exact ball | same | 0.15 %, 0.17 % (limit 2 %) | under 1 s | yes |
| Same ball, PLY as VTK writes it | loads | refused | | | no |
| Same ball, PLY cleaned, binary and text | picture area of an exact ball | same | 0.15 %, 0.17 % (limit 2 %) | under 1 s | yes |
| 32-bit EXR written and read back | identical | identical | 0 | under 0.1 s | yes |
| 8-bit PNG written and read back | identical | identical | 0 | under 0.1 s | yes |

The worst-pixel limit of 1 % was set before the run and ignored normal sampling noise. We
replaced it with the noise ratio, which shows the difference is noise and not lost light.

Speed for 256 x 256 pixels, 16 samples, one core, three runs in a row:

| Variant | Run 1 | Run 2 | Run 3 |
|---|---|---|---|
| scalar | 0.47 s | 0.46 s | 0.39 s |
| llvm | 0.35 s | 0.18 s | 0.19 s |

## Trouble and fixes

| What happened | Cause | Fix |
|---|---|---|
| Loading any scene waits for ever, using no CPU, when the process may use only one CPU | The helper thread pool gets size 1, and scene loading then waits for a helper that is not there. Seen with both variants | Call `drjit.set_thread_count(2)` before the first scene. It then works even on one CPU |
| `invalid PLY header: unknown token "obj_info"` | VTK writes an `obj_info` line into every PLY file. Mitsuba's reader does not accept it | Remove the line (`clean_ply.py`), or write OBJ |
| llvm variant: `LLVM shared library ("libLLVM.so") could not be found` | The package does not contain LLVM. It looks for it on the computer | Install LLVM and set `DRJIT_LIBLLVM_PATH` |
| The same message with LLVM 17 present | LLVM 17 was not accepted. 18, 20 and 21 were | Use 18 or newer; `libllvm21` from conda-forge works |

## What this means for the plan

- Always set the thread count to at least 2. This matters for one-CPU cluster jobs and small
  containers, where a run would otherwise hang without a message.
- Ship LLVM with the platform, or use the scalar variant as a fallback. Scalar needs nothing extra.
- After its first run, llvm was about twice as fast here on one core, even for this tiny scene.
- Reads PLY and OBJ, reads and writes EXR and PNG. Clean VTK's PLY files first; prefer binary,
  as Mitsuba warns that text PLY is slow.
- Light tests need limits based on sampling noise, not a fixed limit per pixel.
- Not tested: GPU variants, spectral variants, textures, moving meshes, and scenes from OpenUSD.
