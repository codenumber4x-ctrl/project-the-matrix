# References

Links to tools are on their own pages in `tools/`.

```{toctree}
:hidden:

muscle-data
ear-shapes
hearing
```

## Models and data

| Subject | Source |
|---|---|
| Reference anatomy, CC BY-SA 4.0 | [Z-Anatomy](https://github.com/Z-Anatomy/Models-of-human-anatomy) |
| Shapes for tests, CC BY 4.0, [proposed](../decisions/0021-bodyparts3d-for-tests.md) | [BodyParts3D](https://dbarchive.biosciencedbc.jp/en/bodyparts3d/download.html) |
| Human muscle measurements, for the gracilis | [Muscle data](muscle-data.md) |
| The ear in Z-Anatomy, compared with human ears, and a first study | [Ear shapes](ear-shapes.md) |
| Hearing, from sound to the nerve, compared with people | [Hearing](hearing.md) |
| Muscle model comparison, with code and data | [Millard et al., 2013](https://pubmed.ncbi.nlm.nih.gov/23445050/), [data](https://simtk.org/projects/opensim_muscle) |
| Muscle in crash simulation | [Extended Hill model in LS-DYNA](https://www.ncbi.nlm.nih.gov/pmc/articles/PMC5581498/) |
| 3D muscle on Z-Anatomy | [Z-Twin preprint](https://arxiv.org/abs/2612.05768) |
| Braided-tube muscle, finite elements | [McKibben study](https://journals.sagepub.com/doi/10.1177/1045389X17698245) |

## Test problems

| Subject | Source |
|---|---|
| Contact, ten problems | [NAFEMS R0081](https://www.nafems.org/publications/resource_center/r0081/) |
| Cook's membrane and contact, several solvers | [CoFEA](https://cofea.readthedocs.io/en/docs-dev/benchmarks/002-cook-membrane/index.html) |
| Fluid-structure | [Turek and Hron](https://typeset.io/pdf/proposal-for-numerical-benchmarking-of-fluid-structure-5e6j2wbnnf.pdf) |
| Room sound | [BRAS database](https://depositonce.tu-berlin.de/items/38410727-febb-4769-8002-9c710ba393c4) |
| Room sound, wave methods | [Pilot studio](https://data.mendeley.com/datasets/62nm9fvh42/1) |

Still to find: full reference values for the heated cavity, muscle data at partial
activation, and skin and contact pressure measurements. Check the licence of each dataset
before storing it.

## Methods and standards

| Subject | Source |
|---|---|
| Robust tetrahedral meshing | [fTetWild paper](https://arxiv.org/pdf/1908.03581) |
| Exchange of simulation models | [FMI 3.0](https://fmi-standard.org/docs/3.0) |
| Ear response files | [SOFA conventions](https://www.sofaconventions.org/) |
| Result file layout | [VTK file formats](https://docs.vtk.org/en/v9.4.2/design_documents/VTKFileFormats.html) |
| GPU use in PETSc | [PETSc roadmap](https://petsc.org/main/overview/gpu_roadmap/) |
| Files on large clusters | [Oak Ridge advice](https://www.olcf.ornl.gov/wp-content/uploads/2015/02/OLCF-IO-Best-Practices.pdf) |
| MPI in containers | [Apptainer and MPI](https://apptainer.org/docs/user/1.5/mpi.html) |
| GPU on WSL2 | [NVIDIA guide](https://docs.nvidia.com/cuda/pdf/CUDA_on_WSL_User_Guide.pdf) |
| Separate programs and the GPL | [GPL questions](https://www.gnu.org/licenses/old-licenses/gpl-2.0-faq.html) |
| Testing scientific software | [QMCPACK's automatic tests](https://arxiv.org/pdf/2307.11502) |
| Architecture template | [arc42](https://arc42.org/overview) |
| Decision template | [MADR](https://adr.github.io/madr/) |
