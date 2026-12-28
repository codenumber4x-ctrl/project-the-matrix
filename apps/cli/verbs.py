"""The commands that also work on single files. No rules or calculations live here."""

from pathlib import Path

from matrix import files, study
from matrix.cli.answers import run_text
from matrix.cli.output import ask_unit, say
from matrix.cli.send import project_folder, send
from matrix.cli.table import only_one, split
from matrix.errors import Problem
from matrix.manager import registry

STUDY_ENDINGS = (".yaml", ".yml")


def study_file(name: str) -> str:
    """A file, or the name of a study in the folder studies/."""
    inside = Path("studies") / f"{name}.yaml"
    return str(inside) if not Path(name).exists() and inside.is_file() else name


def is_study(name: str) -> bool:
    """A name that is no file can only be a study of the project."""
    return study_file(name).lower().endswith(STUDY_ENDINGS) or (not Path(name).exists() and project_folder() is not None)


def do_check_study(name: str) -> tuple[list[Problem], str, int]:
    """In a project, it may use the parts of the project."""
    if project_folder():
        value, _ = send("CheckStudy", {"study": name})
        problems = [Problem(**one) for one in value["problems"]]
    else:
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


def do_mesh_parts(names: list[str] | None, again: bool, settings: dict, as_json: bool) -> tuple[str, dict, list]:
    """Parts of the project. Again: from the mesh of one part, or without a name all parts from their shapes."""
    given = {name: value for name, value in settings.items() if value is not None}
    if again and names and len(names) == 1:
        return "MeshAgain", *send("MeshAgain", given | {"mesh": names[0]}, as_json)
    return "GenerateMesh", *send("GenerateMesh", given | ({"again": True} if again else {}) | ({"parts": names} if names else {}), as_json)


def do_mesh(sources: list[str] | None, target: str, unit: str | None, settings: dict,
            as_json: bool) -> tuple[files.Quality, str]:  # fmt: skip
    source = only_one(sources)
    unit = ask_unit(unit, source, as_json)
    say(f"Meshing {source} with fTetWild")
    given = {name: value for name, value in settings.items() if value is not None and name != "options"}
    options = dict(map(split, settings["options"].split(","))) if settings["options"] else None
    made = files.mesh(source, target, unit, options=options, **given)
    return made, "\n".join([
        f"{made.file}: {made.elements} elements, {made.points} points, in {made.seconds:.1f} s",
        f"  wanted element size       {1e3 * made.size_m:.3g} mm",
        f"  volume                    {1e6 * made.volume_m3:.3f} cm3, {100 * made.volume_change:+.2f} %",
        f"  largest change of skin    {1e3 * made.largest_move_m:.3f} mm, both ways",
        f"  allowed, new skin to old  {1e3 * made.max_change_m:.3g} mm",
        f"  worst element shape       {made.worst_shape:.3f} (1 is best, 0 is flat)",
        *(f"  Warning: {problem}" for problem in made.problems),
    ])  # fmt: skip


def do_run(name: str, folder: str | None, cores: int | None, mesh: str | None,
           allow_holes: bool) -> tuple[dict, str]:  # fmt: skip
    run = study.run(study_file(name), folder, cores, mesh, say, allow_holes)
    return {"folder": str(run.folder), "summary": run.summary}, run_text(str(run.folder), run.summary)


def do_doctor() -> tuple[list[registry.ToolState], str, int]:
    states = registry.check_computer()
    lines = []
    for one in states:
        lines.append(f"{one.state:<10} {one.name:<12} {one.does}{f', {one.version[:9]}' if one.version else ''}")
        if one.state != "installed":
            lines.append(f"{'':<10} get it with: {one.get}")
    missing = any(one.needed and one.state != "installed" for one in states)
    lines.append("A tool is missing" if missing else "Ready")
    return states, "\n".join(lines), 5 if missing else 0

