# Projects, files, and formats

## A project folder

```text
arm.matrix/
  project.yaml       name, units, format version
  geometry/          imported originals, never changed
  scene/             OpenUSD: robot, environment, cameras, lights
  materials/         YAML, with units and source of each value
  devices/           sensors and actuators
  studies/           one YAML file per study
  plugins.lock       exact tool and plugin versions
  cache/             meshes and other files that can be rebuilt
  runs/<run-id>/     inputs, settings used, log, results, checkpoints
```

`cache/` and `runs/` are normally left out of Git because of their size.

## Formats

| Data | Format | Why | Not chosen |
|---|---|---|---|
| Settings | YAML, checked against a schema | People can read it and add comments | JSON has no comments |
| CAD | Original file, usually STEP | Keeps exact surfaces | STL loses them |
| Scene | OpenUSD | Handles large scenes made of many files | glTF, kept for export |
| Results | HDF5 in the VTKHDF layout | One file, parallel, opens in ParaView | XDMF needs a second file |
| Images | OpenEXR | Keeps true light values | PNG, for export only |
| Sound | WAV, with loudness stored beside it | Opens anywhere | MP3 loses data |
| Ear response | SOFA acoustic files | The common format for this data | None |
| Solver files | The solver's own | Experts can inspect them | None |

WAV files do not say how loud a sound was, so the loudness is always stored with them.

## A study file

```yaml
format: 1
study: touch
description: Hand presses a warm pipe
steps:
  - id: room
    solver: openfoam
    physics: [air, heat]
    regions: [room]
  - id: press
    solver: febio
    physics: [structure, contact]
    regions: [hand, pipe]
    end_time: 0.5 s
    after: [room]
  - id: signals
    solver: devices
    devices: [palm_skin]
    after: [press]
resources:
  cores: 16
  memory: 64 GB
```

## Which setting wins

Lowest to highest: platform defaults, cluster settings, user settings, project, study,
command line. The final combined settings are saved with every run.

One schema produces the file checks, the GUI forms, and the reference page, so they cannot
disagree.

## Disks

| Place | Used for | Rule |
|---|---|---|
| Linux disk (ext4, XFS) | Everything on a laptop | None |
| WSL2 | Projects | Keep them inside the Linux disk, not under `/mnt/c`, which is slower |
| Cluster home folder | Settings, small projects | Often limited in size |
| Cluster parallel disk (Lustre) | Results | A few large files. Many small files are slow |
| Disk inside a compute node | Temporary files | Copy results back before the job ends |

Size guide: 10 million mesh points with 10 values each need about 0.8 GB per saved step,
so 1,000 steps need about 0.8 TB. The preflight check shows this before a run.

## Designs

```{spec} Projects are saved safely
:id: DES-CORE-002
:status: approved
:links: REQ-START-003, REQ-OUT-001

Write to a temporary file, check it, then replace the old one. Settings save
automatically. An older format is upgraded on a copy, never in place.
```

```{spec} Projects open with missing tools
:id: DES-CORE-003
:status: approved
:links: REQ-START-002

The project keeps settings for unknown tools unchanged, marks the affected items, and
offers to install what is missing.
```

```{spec} Every result carries its origin
:id: DES-OUT-001
:status: approved
:links: REQ-OUT-001

A run folder holds the combined settings, input fingerprints, tool versions, computer
details, and random seeds. Exported figures store the run ID.
```
