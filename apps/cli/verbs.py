"""One short command for each task. No rules or calculations live here."""

from pathlib import Path

from matrix import computer, files, study
from matrix.cli.output import say
from matrix.errors import Problem

STUDY_ENDINGS = (".yaml", ".yml")


def study_file(name: str) -> str:
    """A file, or the name of a study in the folder studies/."""
    inside = Path("studies") / f"{name}.yaml"
    return str(inside) if not Path(name).exists() and inside.is_file() else name


def is_study(name: str) -> bool:
    return study_file(name).lower().endswith(STUDY_ENDINGS)


def do_check_study(name: str) -> tuple[list[Problem], str, int]:
    problems = study.check(study_file(name))
    stops = [p for p in problems if p.level == "stop"]
    lines = [f"{'Mistake' if p.level == 'stop' else 'Warning'}: {p}" for p in problems]
    lines.append(f"{len(stops)} mistakes" if stops else "Ready to run")
    missing_only = bool(stops) and all(p.code == "E-MISSING" for p in stops)
    return problems, "\n".join(lines), 0 if not stops else 5 if missing_only else 3


def do_check_file(name: str, unit: str | None) -> tuple[files.Report, str, int]:
    found = files.check(name, unit)
    size = [1e3 * (high - low) for low, high in zip(found.low_m, found.high_m, strict=True)]
    lines = [
        f"{found.file}: a {found.kind}",
        f"  {found.points} points, {found.triangles} triangles" + (f", {found.elements} elements" if found.elements else ""),
        f"  size    {size[0]:.2f} x {size[1]:.2f} x {size[2]:.2f} mm",
        f"  volume  {1e6 * found.volume_m3:.3f} cm3" + ("" if found.closed else ", not exact, because the skin is not closed"),
        f"  skin    {1e4 * found.area_m2:.2f} cm2, {'closed' if found.closed else 'not closed'}, pieces: {found.pieces}",
    ]
    if found.worst_shape is not None:
        lines.append(f"  worst element shape  {found.worst_shape:.3f} (1 is best, 0 is flat)")
    lines += [f"  Problem: {problem}" for problem in found.problems]
    return found, "\n".join(lines), 3 if found.problems else 0


def do_mesh(source: str, target: str, unit: str | None, size: str | None, max_change: str | None,
            cores: int, limit: str) -> tuple[files.Quality, str]:  # fmt: skip
    say(f"Meshing {source}")
    made = files.mesh(source, target, unit, size, max_change, cores, limit)
    return made, "\n".join([
        f"{made.file}: {made.elements} elements, {made.points} points, in {made.seconds:.1f} s",
        f"  wanted element size       {1e3 * made.size_m:.3g} mm",
        f"  volume                    {1e6 * made.volume_m3:.3f} cm3, {100 * made.volume_change:+.2f} %",
        f"  largest change of skin    {1e3 * made.largest_move_m:.3f} mm, both ways",
        f"  allowed, new skin to old  {1e3 * made.max_change_m:.3g} mm",
        f"  worst element shape       {made.worst_shape:.3f} (1 is best, 0 is flat)",
        *(f"  Warning: {problem}" for problem in made.problems),
    ])  # fmt: skip


def tissue_lines(found: dict, checks: dict) -> list[str]:
    lines = [
        f"  largest movement        {1e3 * found['largest_movement_m']:.4g} mm",
        f"  largest stress          {1e-6 * found['largest_von_mises_Pa']:.4g} MPa (von Mises)",
        f"  99 % of elements below  {1e-6 * found['von_mises_of_99_percent_of_elements_below_Pa']:.4g} MPa",
        f"  volume ratio            {found['volume_ratio_smallest']:.4f} to {found['volume_ratio_largest']:.4f}",
    ]
    for region, force in found["force_on_held_regions_N"].items():
        lines.append(f"  force on {region:<14} {force[0]:.4g}, {force[1]:.4g}, {force[2]:.4g} N")
    if checks["force_left_over"] is not None:
        lines.append(f"  forces left over        {checks['force_left_over']:.1e} of the force through the part")
    return lines


def range_lines(found: dict) -> list[str]:
    """For physics where nothing moves, such as a flow: how low and high each field goes at the end."""
    return [f"  {name:<24}{ends['smallest']:.4g} to {ends['largest']:.4g}" for name, ends in found.items()]


def do_run(name: str, folder: str | None, cores: int | None, mesh: str | None) -> tuple[dict, str]:
    run = study.run(study_file(name), folder, cores, mesh, say)
    found, checks = run.summary["results"], run.summary["balance"]
    lines = [f"{run.folder}", *(tissue_lines(found, checks) if "largest_movement_m" in found else range_lines(found))]
    lines += [f"  Warning: {warning}" for warning in run.summary["warnings"]]
    lines.append("  Open result.vtu in ParaView. All numbers are in summary.json")
    return {"folder": str(run.folder), "summary": run.summary}, "\n".join(lines)


def do_doctor() -> tuple[list[computer.ToolState], str, int]:
    states = computer.check_computer()
    lines = []
    for one in states:
        lines.append(f"{one.state:<10} {one.name:<12} {one.does}{f', {one.version[:9]}' if one.version else ''}")
        if one.state != "installed":
            lines.append(f"{'':<10} get it with: {one.get}")
    missing = any(one.needed and one.state != "installed" for one in states)
    lines.append("A tool is missing" if missing else "Ready")
    return states, "\n".join(lines), 5 if missing else 0

