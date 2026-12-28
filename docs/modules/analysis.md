<!-- Written by build_modules.py from source/. Change the source, not this page. -->

# Compare, fit, and report

Runs on request.

| | |
|---|---|
| Runs | As its own process, `matrix-analysis` |
| Folder | `engine/analysis/` |
| Written in | Python |
| Modules | 4 |
| Functions | 15 |

(compare)=
## Compare: `compare`

Is the model right?

**Files:** `compare.py`, `datasets.py`  
**For:** {need}`REQ-FIT-001`, {need}`REQ-VIEW-005`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `load_dataset(path: Path) -> DatasetId` | Measured data, with units, error, and source | [`units.parse_quantity`](core.md#units) | E-READ |
| `compare_run(run: RunId, data: DatasetId) -> Comparison` | Error over time and place, with its range | [`reader.read_signal`](results.md#reader), [`compare.load_dataset`](analysis.md#compare) |  |
| `compare_runs(runs: list[RunId]) -> Comparison` | Differences between runs | [`reader.read_field`](results.md#reader), [`history.compare`](core.md#history) |  |
| `compare_picture(image: Path, photograph: Path) -> PictureError` | Where a render differs from a photograph |  |  |

**Used by:** [fit](analysis.md#fit), [hearing](devices.md#hearing), [results_api](python.md#results-api)

(equations)=
## The user's own equations: `equations`

Own PDEs and ODEs, checked before solving.

**Files:** `equations.py`  
**For:** {need}`REQ-PHY-004`, {need}`REQ-FIT-003`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `parse_equation(text: str) -> Equation` | Reads the weak form or an ODE |  | E-EQUATION |
| `check_equation(equation: Equation) -> list[Problem]` | Units, unknowns, missing conditions | [`units.dimension_of`](core.md#units) | E-EQUATION |
| `make_exact_test(equation: Equation) -> Comparison` | Tests it against a made-up exact answer | [`fenicsx.solve`](adapters.md#fenicsx), [`sundials.solve_ode`](adapters.md#sundials) |  |

**Used by:** [fenicsx](adapters.md#fenicsx)

(fit)=
## Fit: `fit`

Which values make the model right, and how sure is that?

**Files:** `fit.py`, `surrogate.py`  
**For:** {need}`REQ-FIT-002`, {need}`REQ-FIT-003`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `choose_parameters(study: StudyId) -> list[Parameter]` | With range and source |  |  |
| `screen(parameters: list[Parameter]) -> list[Influence]` | Which ones matter | [`study.sweep`](engine.md#study), [`fit.choose_parameters`](analysis.md#fit) |  |
| `make_quick_model(runs: list[RunId]) -> QuickModel` | Stands in for slow runs, with its error |  |  |
| `fit(parameters: list[Parameter], data: DatasetId) -> FitResult` | Values with ranges | [`pymc.sample`](adapters.md#pymc), [`study.sweep`](engine.md#study), [`compare.compare_run`](analysis.md#compare), [`fit.make_quick_model`](analysis.md#fit) | E-FIT |
| `judge(fit: FitResult, kept: DatasetId) -> Comparison` | On data not used for the fit | [`compare.compare_run`](analysis.md#compare) |  |

(report)=
## Reports and packages: `report`

Others can repeat the work.

**Files:** `report.py`, `package.py`  
**For:** {need}`REQ-OUT-001`, {need}`REQ-OUT-002`, {need}`REQ-OUT-003`

| Function | Does | Calls | Errors |
|---|---|---|---|
| `make_report(runs: list[RunId], parts: list[str]) -> Path` | HTML or PDF | [`origin.stamp`](results.md#origin), [`balance.force_balance`](results.md#balance) |  |
| `make_package(project: Path, options: PackageOptions) -> Path` | One file. Private items are left out and listed | [`privacy.remove_private`](core.md#privacy), [`files.fingerprint`](core.md#files) |  |
| `test_package(package: Path) -> list[Problem]` | Opens it in a clean folder | [`project.open_project`](core.md#project) |  |
