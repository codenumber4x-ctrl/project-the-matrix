# Slurm and GPU support

How a study becomes cluster jobs, and how GPUs are chosen and shared. The simpler overview
is in [studies, jobs, and clusters](jobs-and-clusters.md).

## From the user's side

The user picks a cluster and presses Run. They do not write job scripts, but can view and
edit the generated one. The GUI shows each job's state, position, output, and cost in core
hours and GPU hours.

```mermaid
sequenceDiagram
  participant D as Desktop
  participant E as Engine on login computer
  participant S as Slurm
  participant N as Compute nodes
  D->>E: study, over SSH
  E->>E: copy only missing files
  E->>S: sbatch --test-only
  S-->>E: accepted, or the reason not
  E->>S: sbatch
  S->>N: start when free
  N->>N: check GPU, MPI, and disk, then solve
  N-->>E: progress file
  E-->>D: progress, even after reconnecting
  N->>E: results to the shared disk
```

The engine does not need the desktop to stay connected. Closing the laptop does not stop
the job.

## The cluster's settings file

```yaml
name: lab-cluster
host: login.example.org
scheduler: slurm
scratch: /scratch/$USER
container: apptainer
partitions:
  cpu:
    cores: 64
    memory: 256 GB
    time_limit: 48 h
  gpu:
    cores: 32
    memory: 256 GB
    time_limit: 24 h
    gpus: {type: a100, count: 4, memory: 40 GB, vendor: nvidia}
account: robotics
```

`matrix cluster add` fills in what it can by asking Slurm (`sinfo`, `scontrol`). The user
confirms the rest.

## Job shapes

| Study | Slurm feature | Example |
|---|---|---|
| One solver, one computer | One task, many cores | FEBio |
| One solver, many computers | Many MPI tasks | OpenFOAM, FEniCSx |
| Steps in order | `--dependency=afterok` | Room air, then body |
| Many variations | `--array=0-199%20`, at most 20 at once | Parameter fitting |
| Coupled, same kind of node | One job, several steps | FEBio with FEniCSx |
| Coupled, different nodes | Heterogeneous job | FEBio on CPU nodes, sound on a GPU node |
| Film frames | Array, one image per task | Mitsuba 3 |

Slurm does not allow arrays of heterogeneous jobs. A sweep of coupled studies is therefore
sent as separate jobs, with a limit set by our job manager.

### One solver

```bash
#!/bin/bash
#SBATCH --job-name=touch-press
#SBATCH --partition=cpu
#SBATCH --nodes=1 --ntasks=1 --cpus-per-task=32
#SBATCH --mem=128G --time=12:00:00
#SBATCH --signal=B:USR1@600 --requeue
export OMP_NUM_THREADS=$SLURM_CPUS_PER_TASK
srun apptainer exec engine.sif matrix job run touch/press
```

### Coupled on two kinds of node

```bash
#!/bin/bash
#SBATCH --partition=cpu --ntasks=1 --cpus-per-task=32 --mem=128G
#SBATCH hetjob
#SBATCH --partition=gpu --ntasks=1 --gpus-per-node=a100:1 --cpus-per-task=8
srun --het-group=0 matrix job run hearing/body &
srun --het-group=1 matrix job run hearing/sound &
wait
```

These are examples. They are tested on a small Slurm cluster in containers, then on a real
one in trial T10.

## Time limits, stopping, and continuing

1. Slurm warns the job 10 minutes before its limit, using `--signal`.
2. The engine asks the solver to save, and checks the file.
3. The job ends, and a new one continues from the saved point.
4. If a node fails, the job returns to the queue and does the same.
5. After three failures at the same simulated time, it stops and explains why.

The warning time grows with the size of the saved file. A solver that cannot save is never
split across time limits, and the user is told before the run.

## Files

| What | Where |
|---|---|
| Inputs and results | Shared scratch disk |
| Temporary solver files | Disk inside the node |
| Settings and small logs | Home folder |

Files are compared by content, so an unchanged mesh is sent once. Large results stay on the
cluster and are viewed through ParaView. Many clusters delete old scratch files, so the GUI
shows the age of results and offers to copy them.

## Which work gains from a GPU

| Work | Tool | GPU | Expected use |
|---|---|---|---|
| Sound waves | PFFDTD | NVIDIA, several in one computer | Strongly recommended |
| Final images | Mitsuba 3 | NVIDIA. CPU otherwise | Recommended |
| Large custom PDEs | MFEM, PETSc | NVIDIA and AMD, some Intel | Useful for large models |
| Viewing large results | ParaView | Most | Recommended |
| Tissue and contact | FEBio | None found | Choose fast CPU cores and memory |
| Room air | OpenFOAM | Add-ons only | CPU first |
| Whole-body motion | Chrono | Not for its FEA, as far as we found | CPU first |

So for our main problem, tissue in contact, a GPU does not help yet. This is a limit of the
tools, not of the design. A GPU solver could be added later as another adapter.

## Choosing a GPU

| Question | How it is decided |
|---|---|
| Is one needed? | The tool's catalogue entry says required, optional, or unused |
| Which maker? | The tool states NVIDIA, AMD, or Intel. The cluster file states what exists |
| Which type? | Smallest type whose memory fits the estimate |
| How many? | Only as many as the tool can use on one computer |
| Is the driver new enough? | Checked on the node before solving, since the login computer often has no GPU |

Memory estimates for grid methods are simple:

```text
memory = cells x bytes per cell
sound: 12 million cells x about 10 bytes  =  0.12 GB   (2 kHz room)
       12 billion cells x about 10 bytes  =  120 GB    (20 kHz room, several GPUs)
```

The bytes per cell shown are a planning guess and are replaced with measured values in
trial T8.

If memory runs out, the job reports the size needed and the largest frequency, mesh, or
image that would fit. It does not lower quality without asking.

**Slurm details that affect us:** the `--gpus` options work only on clusters using Slurm's
`cons_tres` setting, so we fall back to `--gres=gpu:type:count`. A job must not mix requests
with and without a GPU type.

**Sharing one GPU:** Slurm offers this through MPS, MIG, and shards, where the cluster has
turned them on. We support them for small jobs such as single images, after stage 8.

## CPU cores and memory

- Threads are fixed to cores, and each solver's thread count is set, so two solvers never
  use the same cores.
- For coupled runs, cores are divided in proportion to measured time per step.
- MPI is matched to the cluster's own version. `matrix doctor` tests it.
- A short scaling test (1, 2, 4, 8 computers) shows where more hardware stops helping.

## Same answer everywhere

Adding numbers in a different order changes the last digits, so runs on different hardware
are not identical. Results must agree within the study's tolerance. GPU runs in single
precision are compared once with a double precision run.

## Other schedulers

The job manager uses five actions: submit, status, stop, output, and limits. Slurm is first.
PBS and LSF can be added as plugins.

## Designs

```{spec} Generated job scripts
:id: DES-SLM-001
:status: approved
:links: REQ-RUN-003, REQ-RUN-002

Scripts are generated from the study and the cluster file, saved with the run, and can be
edited. Slurm checks them before they are sent.
```

```{spec} Survive time limits and lost connections
:id: DES-SLM-002
:status: approved
:links: REQ-RUN-004

Save before the time limit, continue in a new job, and keep running when the desktop
disconnects.
```

```{spec} GPU chosen from needs
:id: DES-SLM-003
:status: approved
:links: REQ-RUN-002, REQ-RUN-003

Match the tool's supported makers and estimated memory with the GPUs available. Use the CPU
where the tool allows it, and always say which was used.
```

```{spec} Only changed files travel
:id: DES-SLM-004
:status: approved
:links: REQ-RUN-003

Files are identified by content. Results stay on the cluster unless requested.
```

Sources: [Slurm GPUs](https://slurm.schedmd.com/gres.html),
[sbatch](https://slurm.schedmd.com/sbatch.html),
[heterogeneous jobs](https://slurm.schedmd.com/heterogeneous_jobs.html).
