# Pixi

**Result:** works

## Tested

| Item | Value |
|---|---|
| Version really installed | 0.87.0, the planned version |
| Source | conda-forge |
| Install size | 436 MB, together with Apptainer |
| Install time | 5 s, together with Apptainer |
| Date | 27 December 2026 |

## How to repeat

The task script is kept outside the repository. `pixi.toml`:

```toml
[workspace]
name = "two-environments"
channels = ["conda-forge"]
platforms = ["linux-64", "win-64", "osx-arm64"]

[feature.solve.dependencies]
python = "3.13.*"
numpy = "*"

[feature.solve.tasks]
beam = "python beam.py"

[feature.old.dependencies]
python = "3.11.*"

[feature.old.tasks]
version = "python -c \"import sys; print(sys.version_info[:2])\""

[environments]
solve = ["solve"]
old = ["old"]
```

```bash
pixi lock
pixi run -e solve beam
pixi run -e old version
pixi install --locked --all
```

## Results

| Check | Expected | Got | Error | Run time | Pass |
|---|---|---|---|---|---|
| Lock three platforms from Linux | `pixi.lock` | 56 KB file | | 1 s | yes |
| Task in the first environment: beam tip deflection | 0.333333 | 0.333333, Python 3.13, NumPy 2.5.5 | 2e-13, limit 1e-8 | 1.3 s with install | yes |
| Task in the second environment | Python 3.11 | Python 3.11 | | | yes |
| `--locked` with an unchanged project | accepted | accepted | | | yes |
| `--locked` after changing a version in `pixi.toml` | refused | refused: lock file not up-to-date | | | yes |

The two environments took 407 MB, with a 152 MB cache.

## Trouble and fixes

| What happened | Cause | Fix |
|---|---|---|
| None met | | |

## What this means for the plan

- One project can hold environments with different Python versions. Tools that disagree on versions can stay apart.
- Use `--locked` in automatic builds, so a changed project with an old lock file stops the build.
- Lock files for Windows and macOS can be made on Linux. Only Linux was installed and run.
- `--all` also creates an empty `default` environment.
- MOOSE comes from its own channel, which must be listed in the project.
