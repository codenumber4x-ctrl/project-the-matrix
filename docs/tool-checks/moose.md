# MOOSE

**Result:** works with limits

## Tested

| Item | Value |
|---|---|
| Version really installed | moose 2026.12.14, MPICH build, with PETSc 3.26.2 |
| Source | https://conda.software.inl.gov/public, with conda-forge. Not on conda-forge alone |
| Install size | 6.4 GB unpacked. The MOOSE package itself is a 410 MB download |
| Install time | 98 s |
| Date | 27 December 2026 |

## How to repeat

The scripts are kept outside the repository.

```bash
micromamba create -n moose -c https://conda.software.inl.gov/public -c conda-forge "moose=2026.12.14=mpich"
micromamba activate moose
export OMP_NUM_THREADS=1
mpiexec -n 1 combined-opt -i hertz.i
mpiexec -n 2 combined-opt -i hertz.i Mesh/Partitioner/nx=2   # split line crosses the contact surface
mpiexec -n 2 combined-opt -i hertz.i Mesh/Partitioner/ny=2   # each body on its own process
```

The contact inputs share these settings: E = 1000, Poisson 0.3 for both bodies, radius 10, LU solver
MUMPS, `patch_update_strategy = always`. In 2D the ball is a cylinder pushed down by 0.03, in 3D a
ball pushed down by 0.15.

## Results

Limits: beam 1 %, 2D peak pressure 5 %, friction ratio 3 %, 3D peak pressure 10 %. Only the 3D limit was
set before running. The others were set after first results, so treat the node-face kinematic
pass, at 4.7 %, with care. The expected peak pressure is Hertz's formula for the force that was computed.

| Check | Expected | Got | Error | Run time | Pass |
|---|---|---|---|---|---|
| Clamped beam, tip deflection | 0.04024 | 0.040237 | 0.01 % | 1.1 s | yes |
| 2D Hertz, mortar, peak pressure | 11.62 | 11.68 | 0.5 % | 3.7 s | yes |
| 2D Hertz, node-face kinematic, peak pressure | 11.62 | 12.17 | 4.7 % | 4.4 s | yes, just |
| 2D Hertz, node-face penalty | 11.62 | no solution | | 10 s | no |
| 2D sliding with friction 0.3, force ratio | 0.3 | 0.2988 | 0.4 % | 5.4 s | yes |
| 3D Hertz, node-face kinematic, 55,076 unknowns | 45.4 | 45.65 | 0.5 % | 32 s | yes |
| 3D Hertz, mortar | 45.4 | stops with an error | | 2 s | no |

Kratos solved the same 2D Hertz problem and gave force 3.8622 and peak 11.679. MOOSE mortar gave 3.8622
and 11.680. See `kratos.md`.

### Contact with 1 and 2 MPI processes (trial T5)

Force on the base, last step. "Largest difference" is relative and covers forces and pressures at every step.

| Case | 1 process | 2, split across the contact | 2, one body each | Largest difference |
|---|---|---|---|---|
| 2D mortar, no friction | 3.8622356099638 | 3.8622356099638 | 3.8622356099638 | below 1e-12 |
| 2D node-face kinematic | 3.8627699167915 | 3.8627699167915 | 3.8627699167915 | below 1e-12 |
| 2D mortar, sliding, sideways force | -2.0330238747276 | -2.0330238747276 | -2.0330238747276 | below 1e-11 |
| 3D node-face kinematic | 40.094498459623 | 40.094498459623 | 40.094498459623 | below 1e-12 |
| 3D run time | 31.7 s | 26.8 s | 19.6 s | |

In the sliding case, one step took 9 Newton iterations in place of 10 when split across the contact. The small 2D cases were slower with 2 processes. The timings come from a shared, busy computer and are
only a hint.

**What this does and does not show.** Contact works across MPI processes, and the answer does not
change. It was tried on one computer, with 2 processes, small strain, and simple elastic
bodies. Several computers, more processes, large deformation, friction in 3D, and 3D mortar are still open.

## Trouble and fixes

| What happened | Cause | Fix |
|---|---|---|
| Mortar contact force 54 % too high (5.92, not 3.86), with no warning | Mortar adds 1D elements on the contact surface. A solid mechanics block without a `block` line gives them stiffness too | Give `block = '1 2'` in the solid mechanics block and in each material |
| Peak pressure doubled near the symmetry line | The end nodes of the contact surface were dropped | `correct_edge_dropping = true` |
| 3D mortar stops with a MetaPhysicL error, for both hexahedra and tetrahedra | The package is built with a derivative size (`ad_size`) of 64, too small. The message names this as the probable cause. MOOSE's own tests ask for 100 to 200 in many cases | Build from source with `--with-derivative-size=200`. Not tried |
| Node-face penalty jumps between two states and never settles, with 1 and 2 processes alike | Contact points switch on and off | Use kinematic or mortar. Penalties of 1e4, 1e5, and 1e6 all failed |
| Top and base forces differed by up to 3 % in the sliding case | `SidesetReaction` integrates stress, which is poor at corners | Sum nodal forces: `extra_vector_tags`, `TagVectorAux`, `NodalSum` |
| `unused parameter order` stops the run | MOOSE treats unused settings as errors | Remove the setting. This strictness is helpful for generated files |

## What this means for the plan

- T5 has a first good answer. MOOSE stays a candidate, and the full trial on several computers is still needed.
- About 164 entries in the contact module's own test lists are limited to 1 process, including the Hertz
  cylinder tests. Contact in parallel is therefore less covered by MOOSE's own testing. Our tests must cover it.
- 3D mortar needs our own MOOSE build. The large pack cannot simply reuse the public package for it.
- Any input generator must always write `block`. A test against Hertz must guard this, because the wrong answer looks normal.
- Pin the dated version and the MPI type. The channel keeps few versions (6 `moose` packages), so keep our own copy.
- Reads text input and Exodus meshes. Writes Exodus and CSV. ParaView 6.2.1 opened the Exodus result.
- The package has no GPU support (no CUDA or Kokkos).
