# Unfinished work of 27 and 28 December 2026

Each "Unfinished work" commit beside this one holds one part, based on 914dbd9. Not reviewed, may not build.

| Folder | Part |
|---|---|
| wf_c678e04c-b70-1 | Core: project, commands, history, settings |
| wf_c678e04c-b70-2 | Engine: study reader in C++, gRPC service, holes stop a run |
| wf_c678e04c-b70-3 | Files: import, export, repair, formats, STEP |
| wf_c678e04c-b70-4 | Tools catalogue, ParaView, results |
| wf_c678e04c-b70-5 | Window |
| wf_7beaee27-5db-1 | Physics and muscle tests, curved elements |
| wf_7beaee27-5db-2 | Robustness tests, muscle activation and fatigue |

To go on with one: `git switch -c part-1 COMMIT`.

Next: join the five parts, then the command line, Python project objects, and shell; the remaining approved
tests; the list of planned functions built or not; README for the window; try the guide from an empty folder;
independent review. Then one private page for the owner: plan against reality, window pictures, commands,
tests with measured values and limits, builds, runs, commits, versions, GPU and cluster summary, how to run.
Body meshes: private Hugging Face dataset, CC BY-SA 4.0, apart from the code.

# How to go on after a usage limit or a restart

Do these in order. Do not start anything again before looking.

1. **Is the computer still the same?** `ls /home/user/project-the-matrix/.claude/worktrees`.
   - Seven folders: everything is there. Go to 2.
   - None: a new computer. `git fetch origin claude/laughing-hopper-r610gn`, then find the newest commit named
     "Save unfinished work beside the code" (`git log --merges --grep "Save unfinished work" -1`). Its message
     lists one commit for each folder. For each: `git worktree add ../FOLDER -b FOLDER COMMIT`.
     Tools: `pixi install --all`, `pixi run -e tools ftetwild`, `pixi run -e tools febio` (about 10 minutes),
     `bash packaging/anatomy/fetch_bodyparts3d.sh`, `bash packaging/anatomy/fetch_z_anatomy.sh`.
2. **What finished?** Read journal.jsonl of the two workflows: wf_c678e04c-b70 (five parts) and wf_7beaee27-5db
   (tests), and the last commit in each folder. A part with its own commit "not saved by itself" is finished.
3. **A part that was cut off:** start one new agent for it, in its present folder, not a new one. Give it the
   same text (the two .js files beside this note, COMMON plus its part), and add: "Someone began this. Read what
   is there with git status and git diff 914dbd9, keep what is good, and finish it." Do not use resumeFromRunId
   for a cut-off part: it would begin again from nothing in an empty folder.
4. **Is the saving still running?** `pgrep -af save.sh`. If not: `setsid nohup SCRATCH/save/save.sh > SCRATCH/save/save.log &`.
   Stop it before the final commit of the joined work, and remove no saved commits.
5. **Body meshes:** `pgrep -af mesh_body.py`. If it ended early, start it again with the same target; it skips
   parts that are done. On a new computer first load the private dataset Numberfour/z-anatomy-meshes into the
   target folder (parts.csv and meshes/). SCRATCH/save/body.py uploads and must find the dataset private.
6. **Join** in this order: core, engine, files, tools, window, then the two test groups. `git merge` each branch
   into claude/laughing-hopper-r610gn, build both presets (release, window), run all tests, also with sanitize.
   Expected clashes: adapters/febio (tools and physics tests), stand-ins for Session, python/bindings/_core.cpp.
7. Then the list under "Next" above.

**Promised to the owner:** one private page with everything (list above), shown here when all is joined and
checked. Every one of the 68 approved tests with its measured value, limit, and true state. Window pictures.
Body results with a picture and the failed parts. WSL2 marked as not tried.
**Do not ask the owner what to use:** the plan decides. Only ask before breaking one of the owner's rules.

**Owner's rule since 28 December, 00:45 UTC:** only ONE agent at a time, for everything, one part after the
other. No workflows and no parallel agents. Computing and building scripts may run. A short note to the owner
when a part is done, not more. Order: core, engine, files, tools, window, physics tests, robustness tests, then
command line, Python objects and shell, remaining tests, README tried from an empty folder, one review, the page.
Each finished part is merged into the main branch, tested, and pushed before the next begins.

**Limits for the one agent, from the owner:** as few tokens as possible. About 40 tool calls for a part, only what
is already begun, no new features, scripts do building and testing and print short summaries. Then stop and report
in 60 words. The lead does not start the next part by itself while the usage limit is low: it waits for the owner
or the reminder of 05:41 UTC.
