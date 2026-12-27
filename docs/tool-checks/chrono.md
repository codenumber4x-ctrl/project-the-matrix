# Project Chrono

**Result:** works with limits

## Tested

| Item | Value |
|---|---|
| Version really installed | PyChrono 10.0.0, Python 3.14.11 (conda-forge). Also PyChrono 10.0.0, Python 3.12, from the makers' own channel `projectchrono` |
| Source | conda-forge, and the `projectchrono` conda channel |
| Install size | 1.5 GB (conda-forge). The makers' package asks for a 2 GB download because it needs MKL and CUDA |
| Install time | 17 s (conda-forge), download partly cached |
| MPI | Not used by the conda-forge package. The makers' package pulls in Open MPI |
| Date | 27 December 2026 |

## How to repeat

The scripts are kept outside the repository during planning. They are named here so that they can be found or rewritten.

```bash
micromamba create -n chrono -c conda-forge pychrono=10.0.0
micromamba run -n chrono python chrono_checks.py

# Package with Pardiso MKL. Normal install, about 2 GB; we did not run this full form:
micromamba create -n chronofull -c projectchrono -c conda-forge pychrono=10.0.0 python=3.12
```

We installed the second package without its CUDA parts (`--no-deps` and the needed libraries by hand).

## Results

Lengths in metres, forces in newtons, step 0.001 s for the pendulum and the soft block unless given.

| Check | Expected | Got | Error | Run time | Pass (limit) |
|---|---|---|---|---|---|
| Rod pendulum from 60 degrees, linearised implicit Euler | 1.75781 s | 1.75782 s | 2e-6 | 0.06 s | yes (0.1 %) |
| Same, HHT with fixed step | 1.75781 s | 1.75781 s | 3e-8 | 0.07 s | yes (0.1 %) |
| Same, Newmark | 1.75781 s | 1.75719 s | 0.04 % | 0.12 s | yes (0.1 %) |
| Same, trapezoidal | 1.75781 s | 1.75475 s | 0.17 % | 0.22 s | no (0.1 %) |
| Cantilever tip, 10 Euler beams; SparseLU, SparseQR, MINRES | 7.8125e-4 | 7.8125e-4 | below 1e-11 | under 0.01 s | yes (1 %) |
| Cantilever tip, ANCF 3333 beams | 7.8223e-4 | 7.8167e-4 | 0.07 % | under 0.01 s | yes (1 %) |
| Cantilever tip, 10-node tetrahedra, 25 along the length | 7.8223e-4 | 7.7467e-4 | 0.97 % | 0.03 s | yes (1 %) |
| Same, solved with Pardiso MKL (makers' package) | 7.8223e-4 | 7.7467e-4 | 0.97 % | 0.12 s | yes (1 %) |
| Cantilever tip, 20-node bricks, node order from the shape functions | 7.8223e-4 | 5.4508e-4 | 30 % | 0.02 s | no (1 %) |
| Same, last four nodes moved round by one | 7.8223e-4 | 7.7607e-4 | 0.79 % | 0.02 s | yes (1 %) |
| Sphere on plane, Hertz indentation, default settings | 9.944e-4 | 7.892e-4 | 21 % | 0.04 s | no (2 %) |
| Same, contact radius set by us | 9.944e-4 | 9.944e-4 | 4e-6 | 0.04 s | yes (2 %) |
| Sphere on plane, contact force | 5.1365 | 5.1365 | 2e-6 | 0.04 s | yes (0.1 %) |
| Soft tetrahedra block on floor, mean contact force | 9.81 | 9.736 | 0.8 % | 2.6 s | yes (1 %) |
| Same, step 0.0002 s | 9.81 | 9.798 | 0.1 % | 15 s | yes (1 %) |
| Same block, shortening under its own weight | 9.81e-4 | 9.77e-4 | 0.4 % | 2.6 s | yes (10 %) |

FEA and contact are both in the Python package and work together. The free solver SparseLU
was enough for every FEA check. Pardiso MKL is optional and exists only in the makers' package.
Neither package has the MUMPS module.

## Trouble and fixes

| What happened | Cause | Fix |
|---|---|---|
| `pychrono.vehicle`, `postprocess`, `pardisomkl`, `parsers`, `irrlicht` cannot be imported | conda-forge builds only the `core`, `fea` and `robot` modules | Use the makers' channel or build from source if they are needed |
| HHT stopped with "Reached minimum allowable step size" | Its automatic step control is on by default and failed on the pendulum | Get the integrator with `CastToChTimestepperHHT` and call `SetStepControl(False)` |
| Trapezoidal pendulum missed the limit | Error only halves when the step halves (0.34, 0.17, 0.09 %) | Use HHT or linearised implicit Euler |
| 20-node brick beam wrong by 30 to 84 % | Chrono 10.0.0 numbers the last four nodes one way in its shape functions and another way in its stiffness code (`ChElementHexaCorot_20.cpp`) | For stiffness, give the last four nodes shifted round by one. Loads that use the shape functions then disagree, so better avoid this element. The 10-node tetrahedron passes |
| Sphere sank 21 % too little | For soft contact (SMC) Chrono did not use the sphere's own radius (0.05 m) but a default of 0.1 m | `ChCollisionInfo.SetDefaultEffectiveCurvatureRadius(r)`. It is one global value |
| Contact force under the soft block jumped between 0 and 42 N | Most likely the contact is too stiff for light FEA nodes at this step. Smaller steps reduced it | Average over time, and use smaller steps. At 0.0002 s it still moved between 2.4 and 18 N |
| First 10-node tetrahedron run was 2.2 % off | Elements stretched 2.5 to 1 along the beam | 25 divisions instead of 10. The limit was not changed |

In the makers' package `core`, `fea`, `irrlicht`, `postprocess` and `pardisomkl` loaded. The modules
`fsi`, `parsers`, `robot`, `vehicle`, `vsg3d` and `sensor` did not, because our hand-made install lacked matching
VulkanSceneGraph and CUDA libraries. This says nothing about the normal install.

## What this means for the plan

- Suitable for whole-body motion with beams, tetrahedra and contact. Read contact forces as averages, not single steps.
- Do not use the 20-node brick in 10.0.0. Add a beam test for every element type we allow.
- Contact depth is not reliable until the radius is set for each case. Detailed contact stays with FEBio, as planned.
- Mesh files read by the Python FEA module: TetGen, Abaqus, OBJ and GMF. We found no ParaView writer in the conda-forge package, so our adapter must write results.
- The installer can put the conda-forge package beside FEniCSx and preCICE 3.4 in one environment (checked by the installer only, not run together).
- The conda-forge package does not bring NumPy. List it ourselves.
- Do not depend on Pardiso MKL: it adds a 2 GB download, CUDA, and a separate MKL licence.
