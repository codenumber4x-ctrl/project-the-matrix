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

**28 December, 04:25 UTC:** the owner lifted the one-agent rule and asked for all agents again. The computer had
restarted, nothing was lost. All seven parts go on in their present folders, five at a time, then they are joined.
Whole-body meshing is finished: 899 of 959 parts, 57 failed in the mesh check, 3 in the mesher.
The usage limit resets about 09:10 UTC. If agents are cut off again, see step 3 above.

**Found with the whole-body meshes, to do after joining:** a mesh that changed the volume by up to 99.9 % or moved
the skin by 284 mm still counts as "meshed", with a warning only. Refuse it with E-MESH (suggested: volume over
5 %, or skin moved over 10 times the allowed distance), with a test on the real Popliteal fascia.r. Thin sheets
need another way than fTetWild: shell elements, or a finer setting. True count: 716 good, 163 changed somewhat,
20 damaged, 58 failed, 2 groups. Picture: SCRATCH/bodypic/body.png. Correct `matrix check` advice for these.

## Model of the ear (28 December, 05:09 UTC)
Owner allows the inner ear: decision 0026. Work runs as workflow wf_0aec8408-fb5 (script model-of-the-ear-wf_0aec8408-fb5.js,
resume with resumeFromRunId). Results go to scratchpad ear/results and hf/ear. After it: read the review, merge its
branch into the main branch after the joining of the base, push, upload hf/ear to a private dataset of its own, move the
six small ear bones out of the CC BY-SA dataset, update the progress page (page/gen.py, artifact 88e9fb6b-baea-467c-b459-8e9d19cd977e).

## Paused at 06:12 UTC, 28 December (usage limit at 84 %)
Ear: stopped on purpose. Finished: four searches, the checked specification (hand/ear/hearing-specification.md), and the
shapes with the eardrum study (branch worktree-wf_0aec8408-fb5-5, commit 2e2b375). Not begun: the chain from sound to nerve
and the plan page of hearing. Continue with: Workflow scriptPath model-of-the-ear-wf_0aec8408-fb5.js, resumeFromRunId
wf_0aec8408-fb5. The six finished answers come from the store, nothing is done twice.
Base: all seven parts are finished. The joining (last step of wf_7ad50663-31d) was left running. If the limit cut it off, resume that
run first with resumeFromRunId wf_7ad50663-31d and tell it to go on in its worktree or on the main branch, where it stood.

## 28 December, 09:40 UTC
The base is joined and pushed (38aca9f), then ce2c084 (libegl-mesa0 for ParaView). The ear run was resumed (wf_0aec8408-fb5).
Next: command line for all commands, Python objects and shell; refuse damaged meshes; continue stopped runs; then Chrono and contact.

## 28 December, 10:10 UTC: every part first (decision 0029)
Five builders at work in worktrees agent-*: command line and Python; engine to C++; FEBio set-up (regions, all features, contact, steps,
intervals); flow with OpenFOAM; rendering and sound. All follow BRIEF.md beside this file. If cut off: start each again in its folder.
Ear: paused by the owner. Chain, plan, and shapes are joined in branch worktree-wf_0aec8408-fb5-9 (fc230e5, plan calls its decision 0028),
the review was not finished. Join it later.
Next, when places are free: meshers that can be swapped (Gmsh, Netgen, Manifold); equations of the user (SUNDIALS, FEniCSx);
moving bodies (Chrono); scenes and other file kinds, starter library; then sensors, World view, coupling, fitting, installer.

## Paused at 10:27 UTC, 28 December (usage at 80 %)
Stopped on purpose, all in their worktrees under .claude/worktrees/agent-ID; go on by SendMessage to the ID ("go on where you stopped, merge the main
branch first"), or with a new builder in the same folder if the ID is gone:
- a2cb6f37b5fb2d992 FEBio set-up (reader of Study::setup half done). Resume first of the three: flow waits for setup.cpp and setup_schema.cpp
- aa452723e7bfbeed6 flow with OpenFOAM
- aa2d903017a270f9c rendering (Mitsuba 3 only) and sound; was writing C++ tests with a stand-in renderer
Left running, told to be short: a83e9f49d83d098fb engine to C++, a93c09083e761771f command line and Python.
Joining order: engine, command line, FEBio set-up, flow, rendering. Run the skill check-plan before each. The work of the stopped ones is not reviewed.
After a restart of the computer: start save/save.sh again.

## 14:28 UTC: limit reset
Engine, command line, and FEBio set-up go on. Flow and rendering wait until two of them are done.
Reader of Study::setup is ready on worktree-agent-a2cb6f37b5fb2d992 at 988b769 (90 unit tests pass). When flow starts again, tell it: merge that commit;
its space block goes into setup_schema.cpp and fills Setup::sides before read_conditions runs in read_setup; each part must have a mesh so far
(E-MESH), so add a rule there for a solver that makes its own.

## 15:20 UTC: smaller steps (owner: do not use many tokens)
Flow: only a plain box channel from start to end. Later: real parts with snappyHexMesh, heat, turbulence, all lists in forms, go on, import and export.
FEBio set-up: one whole path, then report. Second round later: every feature by form, steps, curves, modules, .feb import.
Rendering and sound: still paused. Next one to start, also with a small scope: one picture with Mitsuba from start to end.
Command line: merged in the main folder, not committed yet, tests running (join-tests.log, join-window.log). Then fix is_close in mesh_commands.cpp (give it size_m).

## Paused 28 December, about 16:15 UTC (usage at 96 %). Limit resets about 19:20 UTC
Main branch d1a6343: command line joined, GitHub passes 243 + 5. All builders stopped; go on by SendMessage to their IDs, one or two at a time:
1. a83e9f49d83d098fb engine to C++ (c871475): ask for its report, review, join first (conflicts with 988b769 in core/validation/study.hpp, validate.cpp)
2. aa452723e7bfbeed6 flow, box channel (f4168b7): nearly done, ask for the report, review, join
3. a2cb6f37b5fb2d992 FEBio set-up (a171fe1 and 6 uncommitted files): one whole path, then report
4. aa2d903017a270f9c rendering: one picture with Mitsuba from start to end, small scope
Also: examples/README.md line 74 and docs/STATUS.md: say that the skin must also have moved more than one element, and that holes add to the 5 %.

## 19:22 UTC: limit reset. Engine and flow go on; FEBio set-up next, then rendering.

## 19:25 UTC, 28 December: WEEKLY limit at 94 %, resets in about a week. Start NO builders until the owner says so
Main branch is good (d1a6343 and later saves; GitHub 243 + 5 pass). Order when work goes on: engine (merge main, 6 conflicts: apps/cli/verbs.py,
core/validation/read_study.cpp, docs/STATUS.md, docs/modules/index.md, engine/commands/run_commands.cpp, python/matrix/__init__.py), flow, FEBio
set-up, rendering with one picture. One builder at a time, and small scopes.

## Engine in C++ joined and pushed (evening of 28 December). Next: flow (aa452723e7bfbeed6 worktree, merge main first), with a fresh small builder.

## Flow (box channel) joined and pushed, night of 28 December. Next: FEBio set-up (agent-a2cb6f37b5fb2d992), fresh small builder; then one Mitsuba picture.

## Face selection, several parts, contact, steps joined and pushed. Next: one picture with Mitsuba 3 in agent-aa2d903017a270f9c. Also open: OpenFOAM on GitHub, colour range of a result, outline does not list a new region at once.
