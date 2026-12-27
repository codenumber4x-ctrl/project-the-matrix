# preCICE

**Result:** works with limits

## Tested

| Item | Value |
|---|---|
| Version really installed | preCICE and pyprecice 3.4.0, with DOLFINx 0.11.0. Also 3.5.0 in a separate environment |
| Source | conda-forge |
| Install size | 2.0 GB with FEniCSx; 0.9 GB for 3.5.0 with NumPy and SciPy |
| Install time | 27 s; 15 s |
| MPI | MPICH 5.0.1 (3.4.0) and 5.0.3 (3.5.0). The two programs were started without mpirun and talked over sockets, so root needed no option |
| Date | 27 December 2026 |

## How to repeat

The scripts are kept outside the repository during planning. They are named here so that they can be found or rewritten.

```bash
micromamba create -n fenics -c conda-forge fenics-dolfinx=0.11 pyprecice=3.4 mpich scipy
micromamba activate fenics
precice-config-validate precice-config.xml
python participant.py Left &              # own small solver
python participant.py Right               # or: python participant_fenicsx.py
```

## Results

Heat in a square plate cut in two halves, 17 points on the cut, 10 time steps. The left half conducts four
times better than the right. Left sends heat, right sends temperature, repeated until they agree (IQN-ILS).
The reference is the whole plate solved at once.

| Check | Expected | Got | Error (share of peak) | Run time | Pass (limit) |
|---|---|---|---|---|---|
| Own solver on both sides, 3.4.0 | single solver | same | 2e-11 | 2 s | yes (1e-6) |
| Own solver left, FEniCSx right, 3.4.0 | single solver | same | 1e-10 | 3 s | yes (1e-6) |
| Own solver on both sides, 3.5.0 | single solver | same | 2e-11 | not timed | yes (1e-6) |
| Rounds needed for each step | under 50 | 3 to 5 | | | yes |
| Same case without acceleration, at most 20 rounds | expected to fail | grew to 1e98 | | | fails, as it should |

## Trouble and fixes

| What happened | Cause | Fix |
|---|---|---|
| 3.5.0 cannot be installed with DOLFINx 0.11 | preCICE 3.5 needs PETSc 3.26, DOLFINx 0.11 needs 3.25 | Use 3.4.0 until DOLFINx 0.12 is on conda-forge |
| A 3.4.0 program refused to talk to a 3.5.0 program | preCICE forbids mixed versions | One version in every solver environment |
| The run without acceleration never settled, yet both programs ended with exit code 0 and no warning | preCICE goes on after the largest number of rounds | Our job runner must read `precice-*-iterations.log`: 0 in the Convergence column means that step did not settle |

Our run script also deletes any old `precice-run` folder first. This is a precaution, not a trouble we met.

## What this means for the plan

- Plan 3.4.0, not 3.5.0. All solvers, whatever their environment, must use the same preCICE version. This also binds OpenFOAM.
- Use acceleration for two-way coupling. Treat a step that did not settle as an error.
- The configuration is one XML file, with a checking tool `precice-config-validate` that our interface can call.
- The FEniCSx side was about 50 lines without the separate FEniCSx adapter, so our own thin adapter is realistic.
- Not tested: meshes that do not match, more than one process per solver, and different time steps.
