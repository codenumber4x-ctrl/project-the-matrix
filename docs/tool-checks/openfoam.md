# OpenFOAM

**Result:** works with limits

The planned v2612 could not be tested. Versions 2412 and 2606 work.

## Tested

| Item | Value |
|---|---|
| Version really installed | v2412 from conda-forge, and v2606 from the container `opencfd/openfoam-run:2606` |
| Source | conda-forge, and Docker Hub through Apptainer |
| Install size | 1.1 GB for v2412, 272 MB image for v2606 |
| Install time | 18 s for v2412, 92 s for v2606 |
| Date | 27 December 2026 |

## How to repeat

The scripts are kept outside the repository. They write the cases, run them, and read them with ParaView.

```bash
micromamba create -n openfoam -c conda-forge openfoam=2412
micromamba activate openfoam
ln -s mpich-3.3 $CONDA_PREFIX/lib/sys-mpich        # needed for parallel runs, see below
python make_cases.py cases
blockMesh -case cases/channel && icoFoam -case cases/channel
decomposePar -case cases/channel && mpirun -n 2 icoFoam -parallel -case cases/channel
pvpython read_results.py cases                     # ParaView 6.2.1
```

With the container:

```bash
apptainer build of2606.sif docker://opencfd/openfoam-run:2606
apptainer exec --bind $PWD/cases:/cases of2606.sif bash -c \
  'source /usr/lib/openfoam/openfoam2606/etc/bashrc; blockMesh -case /cases/channel; icoFoam -case /cases/channel'
```

The solvers are `laplacianFoam` (bar), `icoFoam` (channel), and `buoyantBoussinesqSimpleFoam` (cavity).

## Results

v2412, 1 process, all values read through ParaView.

| Check | Expected | Got | Error | Run time | Pass |
|---|---|---|---|---|---|
| Bar heating up, largest temperature error | below 0.005 | 0.00026 | | 0.3 s | yes |
| Channel, largest speed error at the outlet region | below 0.015 | 0.00094 | | 8 s | yes |
| Channel, pressure gradient | 0.6 | 0.5993 | 0.1 %, limit 1 % | | yes |
| Heated cavity, Rayleigh 10,000, Nusselt number | 2.243 | 2.2506 | 0.3 %, limit 2 % | 18 s | yes |
| Same, largest sideways speed | 16.178 | 16.192 | 0.1 %, limit 2 % | | yes |
| Same, largest upward speed | 19.617 | 19.611 | 0.03 %, limit 2 % | | yes |

Cavity values are from de Vahl Davis, 1983. v2606 gave the same printed values. Two processes with v2412
did too, to within 0.005 % on the cavity speeds. The parallel cavity took 24 s, slower than one process
because the case is tiny.

## Trouble and fixes

| What happened | Cause | Fix |
|---|---|---|
| `The dummy Pstream library cannot be used in parallel mode` | The conda-forge package puts its MPI library in `lib/mpich-3.3`, but the programs look in `lib/sys-mpich` | The `ln -s` line above |
| `unrecognized argument allow-run-as-root` | conda-forge uses MPICH, and that option belongs to Open MPI | Leave it out |
| The v2612 source link answers 404 | The folder was not on the server on this date. `source/latest` holds v2606 | Wait. See below |
| No v2612 binaries | The release page says Ubuntu, openSUSE, Red Hat, and container packages come in January 2027 | Plan on v2606 or wait |

## What this means for the plan

- Do not pin v2612 yet. Check again after January 2027. The newest version we saw run is v2606.
- For newer versions than 2412, the container is the easy route. It ran the same case folders unchanged.
- The preCICE adapter for OpenFOAM is not packaged on conda-forge or in Ubuntu 24.04. The installed package
  does not contain it. preCICE itself is on conda-forge (3.5.0). We must build the adapter.
- Cases are folders of text files. ParaView reads them directly through an empty `.foam` file, both whole and split by process.
- The MPI type differs by source: MPICH on conda-forge, Open MPI in the container.
