# HDF5

**Results.**

| | |
|---|---|
| Planned version | 2.3.1 |
| Licence | BSD-3 |
| Official links | [source](https://github.com/HDFGroup/hdf5), [documentation](https://docs.vtk.org/en/latest/), [releases](https://github.com/HDFGroup/hdf5/releases) |
| Delivered in | Core |
| First needed in | Stage 3 of the [roadmap](../roadmap.md) |

- **We use it for:** Large results in the VTKHDF layout that ParaView reads.
- **We do not use it for:** Settings.
- **How it runs:** Library, MPI.
- **GPU:** Not needed.
- **Known limits:** File locking can fail on some network disks.
- **Alternatives:** Zarr, ADIOS2.
