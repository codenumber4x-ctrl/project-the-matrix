---
name: check-plan
description: Compares the code with the decision records (MADR), arc42, the LikeC4 map, and the code design, and finds drift. Use it before joining or pushing a finished part, when a tool, language, format, or name is chosen, when the owner asks whether we still follow the plan, and once a week.
---

# Check the plan against the code

The plan holds. The code follows it, or the owner decides on a change. This check finds where they
have parted. It changes no code by itself.

## 1. Run the automatic checks

```bash
python3 tests/check_plan.py                        # languages, tools, GPL, shapes, commands, records
python3 tests/check_ids.py                         # tests against the test plan
python3 docs/modules/build_modules.py --check      # code design and LikeC4 map agree (needs PyYAML)
git log --oneline -30                              # what changed since the last check
```

GitHub runs the same ones at every push. If one fails, that is a finding.

## 2. Read what a program cannot judge

Look at what changed since the last check, not at everything. For each changed part, read:

| Read | Ask |
|---|---|
| `docs/decisions/index.md` and each accepted record that touches the part | Does the code do what "Choice" says? Is a tool, language, or format used that no record names? |
| `docs/architecture/arc42.md`, `overview.md`, `program-flow.md` | Is each thing in the program that should hold it? Does a part use one it may not use? |
| `docs/architecture/map/*.c4` for the part | Do these functions exist by name? Are the calls between them true? |
| `docs/modules/source/` for the part | Do inputs, results, and errors agree with the code? |
| `docs/interfaces/`, and the mockup in `design/gui/` | Do window, command line, and Python offer the same, by the same names? |
| `docs/PLAN.md`, the coverage list | Was an item dropped or made smaller without the owner's word? |
| `CLAUDE.md` | Confidentiality, anatomy, licences, dependencies unchanged |

Check each claim in the code itself. A page that says "built" is not a proof.

## 3. Sort each difference

| Kind | What to do |
|---|---|
| The code is wrong | Correct the code, or open a task with the place and the record |
| The page is old, and the owner had already decided | Correct the page, and the map through `build_modules.py` |
| A decision looks wrong now | Write a new record with status `proposed`. Go on with the accepted one |
| Known, and ending soon | One line in `KNOWN` of `tests/check_plan.py`, with the reason and what ends it |

Never change an accepted record to fit the code. Never add to `KNOWN` only to make the check pass.
If a rule can be checked by a program, add it to `tests/check_plan.py`, with its number.

## 4. Tell the owner

Short, in plain words: what drifted, what was corrected, what needs a decision. Say "no drift found" only
for what was really read, and name it. Add the date and the last commit to the table below.

| Date | Up to commit | Read | Found |
|---|---|---|---|
