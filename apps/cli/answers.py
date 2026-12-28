"""What people read, and the exit code, for each answer of the core. Most answers need nothing of their own."""

import sys
from collections.abc import Callable
from textwrap import shorten

import typer

from matrix.cli import output
from matrix.commands import finished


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


def run_text(folder: str, summary: dict) -> str:
    found, checks = summary["results"], summary["balance"]
    lines = [folder, *(tissue_lines(found, checks) if "largest_movement_m" in found else range_lines(found))]
    lines += [f"  Warning: {warning}" for warning in summary["warnings"]]
    lines.append("  Open result.vtu in ParaView. All numbers are in summary.json")
    return "\n".join(lines)


def of_a_run(run: dict) -> str:
    """Its results, once it has them."""
    if "summary" in run:
        return run_text(run["folder"], run["summary"])
    name = run["run"] or run["folder"]
    return f"{name} is {run['state']}. Follow it with: matrix watch {name}"


def of_the_history(answer: dict) -> str:
    if "python" in answer:
        return answer["python"].rstrip()
    lines = [{name: line[name] for name in ("number", "time", "source", "command", "undone")}
             | {"inputs": shorten(output.plain_text(line["inputs"]), 100)} for line in answer.get("lines", [])]  # fmt: skip
    return output.as_text(lines or answer)


TEXTS: dict[str, Callable[[dict], str]] = {
    "RunStudy": of_a_run,
    "WatchRun": of_a_run,
    "ResumeRun": of_a_run,
    "ShowHistory": of_the_history,
    "RunTool": lambda answer: "" if sys.stdout.isatty() else answer["text"].rstrip(),  # a person has seen it already
}


def show(command: str, value: dict, notes: list, as_json: bool) -> None:
    """Prints an answer. A run that failed and a check that was not passed end with their own exit code."""
    if command in ("RunStudy", "WatchRun", "ResumeRun"):
        finished(value)
    if as_json:
        output.print_result(value | {"notes": [{"code": note.code, "text": note.text, "fix": note.fix} for note in notes]}, True, "")
    else:
        text = TEXTS.get(command, output.as_text)(value) or "Done"
        print(text)
        output.print_warnings([note for note in notes if note.text not in text])
    if value.get("passed") is False:
        raise typer.Exit(3)
