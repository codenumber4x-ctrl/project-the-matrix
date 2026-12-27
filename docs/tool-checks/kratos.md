# Kratos

**Result:** works with limits

## Tested

| Item | Value |
|---|---|
| Version really installed | 10.4.4, Python 3.13 |
| Source | PyPI. Packages exist for Python 3.8 to 3.14, Linux |
| Install size | 799 MB with Python and 14 applications |
| Install time | 17 s |
| Date | 27 December 2026 |

Installed and loaded: StructuralMechanics, FluidDynamics, FSI, ConvectionDiffusion,
ContactStructuralMechanics, CoSimulation, LinearSolvers, MeshMoving, Mapping, ConstitutiveLaws,
Meshing, Metis, Iga, Poromechanics.

Also on PyPI at 10.4.4, not installed: MPM, DEM, RANS.

| Package | State on PyPI |
|---|---|
| Trilinos | Missing |
| SolidMechanics | Missing |
| FluidDynamicsHydraulics | Missing |
| MultilevelMonteCarlo | Old, 9.3.2, no Python 3.13 |
| ParticleMechanics | Old, 9.4.6, replaced by MPM |
| KratosMultiphysics-all | Older, 10.3.1. Name each application instead |

## How to repeat

The scripts are kept outside the repository.

```bash
python3.13 -m venv kratos
kratos/bin/pip install KratosMultiphysics==10.4.4 KratosStructuralMechanicsApplication==10.4.4 \
  KratosContactStructuralMechanicsApplication==10.4.4 KratosConstitutiveLawsApplication==10.4.4 \
  KratosLinearSolversApplication==10.4.4
export OMP_NUM_THREADS=1
kratos/bin/python beam.py out/beam
kratos/bin/python hertz.py out/hertz
```

The run here used a conda-forge Python 3.13 in place of the venv. Install the other applications as
`Kratos<Name>Application==10.4.4`.

## Results

Limits: beam 1 %, contact peak pressure 5 %.

| Check | Expected | Got | Error | Run time | Pass |
|---|---|---|---|---|---|
| Clamped beam 10 x 1, tip deflection, 40 elements | 4.0240 | 4.0237 | 0.007 % | 0.05 s | yes |
| Cylinder on flat (Hertz), peak pressure | 11.623 | 11.679 | 0.5 % | 1.1 s | yes |
| Same, contact half width | 0.423 | 0.415, to the nearest node | 2 % | | |
| Same, force compared with MOOSE | 3.8622 | 3.8622 | below 0.001 % | | yes |

Fluids, heat, fluid-structure, and coupling were only loaded, not solved.

## Trouble and fixes

| What happened | Cause | Fix |
|---|---|---|
| No module `contact_structural_mechanics_analysis` | Contact has no analysis class of its own | Use `StructuralMechanicsAnalysis` and add `contact_settings` to the solver settings |

## What this means for the plan

- Kratos can give the second answer for contact. It agreed with MOOSE to 5 digits on this problem.
- `KratosTrilinosApplication` is not on PyPI. Kratos uses it for distributed solving, so expect one computer
  with threads from the PyPI packages, and a build from source for clusters.
- The tool page says FEBio and Kratos must be packaged by us. For Kratos, PyPI already covers laptop use.
- Input is a JSON settings file, a materials JSON file, and an `.mdpa` mesh, which our code must write.
- Output here was legacy VTK, which ParaView 6.2.1 opened, with all steps.
