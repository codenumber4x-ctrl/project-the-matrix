# Quality goals

What matters most when two good things conflict. The order is a proposal.

| No. | Goal | Means | How we know |
|---|---|---|---|
| 1 | Correct | Results agree with exact answers and published measurements | [Tests](../testing/test-plan.md) with limits set beforehand |
| 2 | Honest | A weak, missing, or unchecked value is shown, never hidden | Every feature is marked Available, Tested, or Validated |
| 3 | General | Any robot, any environment. Muscle is the first case only | No part of the core names a body part or solver |
| 4 | Complete | Every function of every tool can be reached | List compared with [the tool's own](../components/tool-control.md) |
| 5 | Repeatable | A run can be repeated on another computer | Settings, versions, and seeds are saved with each result |
| 6 | Robust | A failing solver does not take the window or data with it | Tests that stop programs on purpose |
| 7 | Clear | A new user finishes a first study without help | A trial with new users. Not planned yet |
| 8 | Fast enough | A small study fits a laptop, a large one a cluster | [Resource check](jobs-and-clusters.md) before each run |

## When goals conflict

| Conflict | We choose | Example |
|---|---|---|
| Correct or fast | Correct | An eye picture is never swapped for a quick view unasked |
| Complete or clear | Both, in layers | Common settings first, all settings one click further |
| General or quick to build | General in design, muscle first in order | Actuators share one form, and muscle is the first |
| One language or best tool | Best tool | C++ and Python, with tools in separate programs |
