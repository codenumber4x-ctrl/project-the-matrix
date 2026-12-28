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

## Hearing

How each is used is on the [hearing page](../components/hearing.md), which also marks what was read only as an abstract or by a
page reader.

| Subject | Source |
|---|---|
| Outer ear, standard head | [ITU-T P.58, 2023](https://www.itu.int/rec/T-REC-P.58-202303-I), [Hammershøi and Møller, 1996](https://vbn.aau.dk/ws/files/227875888/1996_Hammersh_i_and_M_ller_JASA.pdf) |
| Middle ear, circuit | [O'Connor and Puria, 2008](https://doi.org/10.1121/1.2817358), not read. Values from [Heslinga, 2013](https://fse.studenttheses.ub.rug.nl/11566/1/Oscar_Heslinga_2013_TWM.pdf) and [Guan, 2025](https://pmc.ncbi.nlm.nih.gov/articles/PMC12304123/) |
| Middle ear, 3D | [Ebrahimian, 2023](https://pmc.ncbi.nlm.nih.gov/articles/PMC10163043/) |
| Middle ear, measured | [Koch, 2022](https://pmc.ncbi.nlm.nih.gov/articles/PMC9568555/), 366 ears. [Nakajima, 2009](https://pmc.ncbi.nlm.nih.gov/articles/PMC2644388/). [Cho, 2023](https://doi.org/10.1016/j.heares.2023.108721), ear muscles |
| Cochlea, line model | [Neely and Rasetshwane, 2017](https://pmc.ncbi.nlm.nih.gov/articles/PMC6578578/), [Liu and Neely, 2010](https://pmc.ncbi.nlm.nih.gov/articles/PMC2865700/), [Elliott, 2018](https://pmc.ncbi.nlm.nih.gov/articles/PMC5854296/) |
| Cochlea, 3D | [Tubelli, 2025](https://pmc.ncbi.nlm.nih.gov/articles/PMC12411332/), with [data](https://doi.org/10.7910/DVN/NTUHYI) not opened yet. [Kersten, 2024](https://doi.org/10.5281/zenodo.13897017) |
| Cochlea, measured | [Raufer, 2019](https://pmc.ncbi.nlm.nih.gov/articles/PMC6628837/), [Raufer, 2020](https://pmc.ncbi.nlm.nih.gov/articles/PMC7270316/), [Frear, 2018](https://pmc.ncbi.nlm.nih.gov/articles/PMC6923800/), [Shera, 2002](https://pmc.ncbi.nlm.nih.gov/articles/PMC122516/), [Polak, 2022](https://pmc.ncbi.nlm.nih.gov/articles/PMC8946056/), [Avci, 2014](https://pmc.ncbi.nlm.nih.gov/articles/PMC4265794/) |
| Hair cell, synapse, nerve, brain stem | [Verhulst, 2018](https://doi.org/10.1016/j.heares.2017.12.018), [Bruce, 2018](https://doi.org/10.1016/j.heares.2017.12.016) |
| Nerve and brain stem, measured in people | [Huet, 2022](https://pmc.ncbi.nlm.nih.gov/articles/PMC8936603/), [Cargnelutti, 2017](https://pmc.ncbi.nlm.nih.gov/articles/PMC9444743/), [Stamper and Johnson, 2015](https://pmc.ncbi.nlm.nih.gov/articles/PMC4374361/) |
| Hearing threshold | ISO 389-7:2005 and ISO 28961:2012, free previews: [levels](https://cdn.standards.iteh.ai/samples/38976/a4433cb387fd4dcfa10bedde21963364/ISO-389-7-2005.pdf), [spread](https://cdn.standards.iteh.ai/samples/45104/98d077d0f9b9447990c23ee218de6080/ISO-28961-2012.pdf). Under copyright: check before storing whole tables. A 2019 edition of the first changes the lowest and highest tones |
| Balance canals | [Squires, 2004](https://arxiv.org/abs/physics/0305100) |
| Open shapes | See [hearing](../components/hearing.md) and the [software register](../tools/software-register.md) |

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
