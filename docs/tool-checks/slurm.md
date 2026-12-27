# Slurm

**Result:** works

A one-computer test cluster runs in a plain container, without systemd.

## Tested

| Item | Value |
|---|---|
| Version really installed | 23.11.4, with munge 0.5.15 and MariaDB 10.11.14 for accounting |
| Source | Ubuntu 24.04 apt. conda-forge has only 22.05.9 |
| Install size | 22 MB, plus 198 MB for MariaDB |
| Install time | 7 s each |
| Date | 27 December 2026 |

## How to repeat

The start, stop, and job scripts are kept outside the repository. Administrator rights are needed.

```bash
apt-get install -y --no-install-recommends slurmctld slurmd slurmdbd slurm-client munge mariadb-server
```

Start in this order: `munged` (as user munge), `mariadbd` (own data folder and socket), `slurmdbd` (with
`MYSQL_UNIX_PORT` set to that socket), `sacctmgr -i add cluster test`, `slurmctld`, `slurmd`.

Settings in `/etc/slurm/slurm.conf` that matter without systemd or cgroups:

```
SlurmUser=root
ProctrackType=proctrack/linuxproc
TaskPlugin=task/none
JobAcctGatherType=jobacct_gather/linux
AccountingStorageType=accounting_storage/slurmdbd
SelectType=select/cons_tres
SelectTypeParameters=CR_CPU
KillWait=5
NodeName=<host name> CPUs=2 State=UNKNOWN
PartitionName=test Nodes=<host name> Default=YES MaxTime=10 State=UP
```

Jobs sent with `sbatch --parsable`: an array (`--array=1-4`), a dependent job (`--dependency=afterok:<id>`), a job
that fails, a job depending on it (`--kill-on-invalid-dep=yes`), a job over its time limit (`-t 0:10`), and one stopped with `scancel`.

## Results

States from `sacct`. The whole set took 89 s.

| Check | Expected | Got | Error | Run time | Pass |
|---|---|---|---|---|---|
| Array of 4 on 2 processors | COMPLETED | COMPLETED, 2 at a time | | 2 s each | yes |
| Dependent job adds the array's results | 30 | 30 | 0 | under 1 s | yes |
| Job that ends with code 3 | FAILED, 3:0 | FAILED, 3:0 | | under 1 s | yes |
| Job depending on the failed one | never runs | CANCELLED, reason Dependency | | | yes |
| Job over its time limit | TIMEOUT | TIMEOUT, exit code 0:0 | | 75 s | yes |
| Cancelled job | CANCELLED | CANCELLED by 0 | | 1 s | yes |

## Trouble and fixes

| What happened | Cause | Fix |
|---|---|---|
| Services do not start on install | The container has no systemd | Start each daemon by hand, in the order above |
| `sacct` needs a database | Accounting runs through `slurmdbd` and MariaDB | Install MariaDB with its own data folder |
| A 10 s limit ran for 75 s | Slurm counts limits in whole minutes, then checks from time to time | Use limits of whole minutes |
| The job that never ran was missing from the `sacct -X` table | It never started | Ask for it by number: `sacct -j <id>` |

## What this means for the plan

- Slurm submission can be tested automatically without a real cluster. This does not replace a trial on one.
- A job over its limit reports exit code 0:0. The platform must read the state, not the exit code.
- States can carry extra words, such as `CANCELLED by 0`. Match the start of the text.
- Compare job IDs as text: array jobs look like `1_3`, or `1_[3-4]` while waiting.
- This setup runs everything as root and is for testing only. Memory limits and GPUs were not tested.
