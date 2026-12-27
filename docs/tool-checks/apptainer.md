# Apptainer

**Result:** works with limits

## Tested

| Item | Value |
|---|---|
| Version really installed | 1.6.1 |
| Source | conda-forge. Not in Ubuntu 24.04 apt, which has singularity-container 4.1.1 |
| Install size | 436 MB, together with Pixi |
| Install time | 5 s, together with Pixi |
| Date | 27 December 2026 |

## How to repeat

```bash
micromamba create -n tools -c conda-forge apptainer pixi
micromamba activate tools
apptainer build alpine.sif docker://alpine:3.22
apptainer exec --userns alpine.sif cat /etc/alpine-release
apptainer exec --userns --contain --bind $PWD/data:/data alpine.sif cat /data/in.txt
```

A definition file, `t.def`, tests a build with an install step:

```
Bootstrap: docker
From: alpine:3.22
%post
  apk add --no-cache bc
%runscript
  echo "scale=10; 4*a(1)" | bc -l
```

```bash
apptainer build t.sif t.def          # as an ordinary user
apptainer run --unsquash t.sif       # as an ordinary user without /dev/fuse access
```

## Results

| Check | Expected | Got | Error | Run time | Pass |
|---|---|---|---|---|---|
| Download and convert an image, as root | image file | 3.7 MB file | | a few seconds | yes |
| Run it as root, no options | starts | capability error | | | no |
| Run it as root with `--userns` | starts | starts | | | yes |
| Read a file from a bound folder | hello | hello | | | yes |
| Build with an install step, as root | builds | capability error, also with `--userns` | | 2 s | no |
| Same build as an ordinary user | builds | builds | | | yes |
| Run that image: value of pi | 3.1415926532 with `bc` at 10 digits | 3.1415926532 | 0 | | yes |
| Run as an ordinary user, no options | starts | `/dev/fuse` permission denied | | | no |
| Same with `--unsquash`, or from a sandbox folder | starts | starts | | | yes |
| OpenFOAM v2606 image, three flow cases | see `openfoam.md` | all pass | | 29 s | yes |

## Trouble and fixes

| What happened | Cause | Fix |
|---|---|---|
| `Requesting capability set ... while permitted capability set is ...` | This test computer withholds one administrator right (number 24) from root, and Apptainer asks for all of them | Add `--userns`, or run as an ordinary user |
| `failed to open /dev/fuse: Permission denied` | Only root may open `/dev/fuse` here | `--unsquash`, or `apptainer build --sandbox folder image.sif` |
| `fuse2fs not found` | Optional tool is absent | Ignore. It is only for EXT3 images |

## What this means for the plan

- The engine can run without administrator rights, as planned, where user namespaces are allowed.
- Before the first job, a check should try a plain start, then `--userns`, then `--unsquash`, and record which works.
- `--unsquash` unpacks the image on every start. For large images on a cluster, unpack once into a folder.
- Images can be built by an ordinary user from Docker Hub, so Docker is not needed for that step.
- MPI between the container and the host, and GPUs, were not tested.
