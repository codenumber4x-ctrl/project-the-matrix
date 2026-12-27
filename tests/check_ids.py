#!/usr/bin/env python3
"""Compares the TST- IDs in our code with the planned tests in docs/testing.

    python3 tests/check_ids.py

Stops with code 1 if an ID in the code is not in the plan. Prints how many approved tests have
code. Only names and tags of tests count, not comments. A test that carries out only a piece of a
planned test says "part of TST-GEO-105", and is counted apart. Needs only Python.
"""

import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
CODE = ["adapters", "apps", "core", "devices", "engine", "plugins", "python", "tests"]
ENDINGS = {".cpp", ".hpp", ".py", ".txt", ".cmake", ".sh"}
ID = r"TST[-_][A-Z0-9]+[-_][0-9]+"  # test_TST_GEO_102 is allowed, because Python names have no hyphen
PLANNED = re.compile(r"^```\{test\} (?P<name>.+)\n:id: (?P<id>TST-\S+)\n:status: (?P<status>\S+)", re.M)
PART = re.compile(rf"part of[\s\"'(]*{ID}(?:[\s\"',]*(?:and)?[\s\"']*{ID})*", re.I)


def planned_tests() -> dict[str, tuple[str, str]]:
    pages = [ROOT / "docs/testing/test-plan.md", *sorted((ROOT / "docs/testing/cases").glob("*.md"))]
    return {m["id"]: (m["status"], m["name"]) for page in pages for m in PLANNED.finditer(page.read_text("utf-8"))}


def without_comments(text: str, ending: str) -> str:
    if ending in {".cpp", ".hpp"}:
        return re.sub(r"/\*.*?\*/|(?<!:)//[^\n]*", "", text, flags=re.S)
    return re.sub(r"#[^\n]*", "", text)


def ids_in(text: str) -> set[str]:
    return {found.upper().replace("_", "-") for found in re.findall(ID, text)}


def main() -> int:
    plan = planned_tests()
    if not plan:
        print("No planned tests found in docs/testing", file=sys.stderr)
        return 1
    whole: dict[str, list[str]] = {}
    part: dict[str, list[str]] = {}
    unknown: list[str] = []
    for path in sorted(p for folder in CODE for p in (ROOT / folder).rglob("*") if p.suffix in ENDINGS):
        if path == Path(__file__).resolve():
            continue
        text = path.read_text("utf-8")
        place = str(path.relative_to(ROOT))
        unknown += [f"{test} in {place}" for test in sorted(ids_in(text) - plan.keys())]
        text = without_comments(text, path.suffix)
        for test in ids_in(PART.sub("", text)):
            whole.setdefault(test, []).append(place)
        for test in ids_in(" ".join(PART.findall(text))):
            part.setdefault(test, []).append(place)
    part = {test: places for test, places in part.items() if test not in whole}

    for title, found in (("With code", whole), ("With code for a part", part)):
        for test in sorted(found):
            status, name = plan.get(test, ("not in the plan", ""))
            print(f"{title}: {test} ({status}) {name}: {', '.join(found[test])}")
    approved = {test for test, (status, _) in plan.items() if status == "approved"}
    print(f"{len(approved & whole.keys())} of {len(approved)} approved tests have code, "
          f"and {len(approved & part.keys())} more have code for a part")

    for place in unknown:
        print(f"Not in the plan: {place}", file=sys.stderr)
    return 1 if unknown else 0


if __name__ == "__main__":
    sys.exit(main())
