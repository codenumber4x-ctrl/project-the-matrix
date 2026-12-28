# Brief for every builder of The Matrix
Main folder: /home/user/project-the-matrix . You are in a git worktree of your own. First: git fetch -q origin && git merge --no-edit origin/claude/laughing-hopper-r610gn .

What counts now: docs/decisions/0029-every-part-first.md (read it first; its seven points are your definition of finished) and 0027 (the program is C++, Python only for the command line, scripts, and scripts inside a tool). You build platform, not science: small, quick examples that show that everything works. Tune nothing. Do not claim realism.
Read docs/STATUS.md, then only what your part needs: its pages in docs/components, docs/tools, docs/tool-checks (how the tool behaved when tried), docs/inventories, docs/modules/source, docs/interfaces/gui.md, and the mockup of your windows in design/gui (screens and .ui files): the real window follows the mockup.
How the code fits: all actions are commands (core/commands, adapters/commands) on one Session, so that window, command line, and Python get them at once; tools sit behind adapters/contract (a new tool needs a folder and a description); forms in apps/desktop/forms are built from field descriptions; long work runs in the engine. Extend these, do not make a second way. Lists of features come from the tool itself, never typed by hand, and every feature and setting of a tool must be reachable, with a plain search.
Rules: never change the source of a dependency or patch it; binding in released packages or unchanged source at a fixed version is fine. New software: docs/tools/software-register.md, with version and licence; GPL programs run as separate programs only. Shapes come from Z-Anatomy, BodyParts3D (.anatomy in the main folder), or a tool's own released examples; make no 3D shapes of your own, except that a plain box or cylinder made by a mesher's or tool's own function as a room or flow region is allowed. Errors of a user return a value with code, text, and fix. Simple, well factored code, small functions, few comments. Buttons that do nothing must not look usable. Plain English, short sentences, no em dashes, no AI model names. If the plan has a real gap, take the simplest reading and report it.
Tests: write them with the code, for good and bad input, also of the window (tests/window) and of saved intervals. Link an approved test ID only where it is really covered. Never weaken, skip, or loosen a test or limit.
Machine: 4 cores shared with other builders: use at most 2 at a time. Free disk about 14 GB for all: stay under 3 GB, delete build folders at the end. Pixi: /tmp/claude-0/s/029990374933/scratchpad/solve/root/envs/chk_pixi/bin/pixi . `pixi run` does not work in a worktree with a linked .pixi folder: use `pixi shell-hook --frozen` (`-e window` for the window) in the main folder, then cmake and ctest directly in your worktree. For a new tool, add a Pixi feature and environment of its own in pixi.toml with exact versions, install it in your worktree only (`pixi install -e NAME`), and commit pixi.lock. Link .tools and .anatomy from the main folder. Never build in, switch, or change the main folder or other worktrees. Stop only processes you started, by process id, never by name. Never push. Run slow things in parallel parts of about a minute.
Others at work now: command line and Python (python/matrix, apps/cli); engine to C++ (engine/); physics set-up with FEBio (study schema, regions, window pages Physics and Study); flow (adapters/openfoam); rendering and sound (adapters/mitsuba, sound adapters). Keep out of their files where you can, put your things in files of your own, and list each shared file you had to change.
Commit often, in small steps, so that nothing is lost if you are cut off. End each commit message with:
Co-Authored-By: Claude Opus 5.6 <noreply@anthropic.com>
Claude-Session: https://claude.ai/code/session_01WA8PffLVgCzN3WdSvCYqho
Checks before the end: format; release tests; window tests if you touched it; python3 tests/check_ids.py; /tmp/claude-0/s/029990374933/scratchpad/venv2/bin/python docs/modules/build_modules.py --check; /tmp/claude-0/s/029990374933/scratchpad/fresh/v312/bin/sphinx-build -W --keep-going -q -E -b html docs SOME_TEMP_FOLDER.
Report: branch, folder, last commit; for each of the seven points what was really seen to work and how; pictures of your windows (dark), saved in /tmp/claude-0/s/029990374933/scratchpad/window-pics/PART/ ; test counts as measured; what is not done; shared files changed; what you are unsure of.

## Added: the same everywhere
The owner's first concern is that the systems work in harmony, alone and from end to end. Before you add more features, make one test from end to
end for your part and do it three times: through the window (real clicks and fields in tests/window), on the command line, and in the window's
Python console. Start from an empty project, import, mesh, select, set conditions and intervals, run, look at saved results, undo and redo, save,
close, open again. All three must give the same project file, the same run settings, and the same numbers. Breadth comes after this passes.

## Added: the decision records rule
Every choice of a tool, language, or format follows docs/decisions and docs/PLAN.md. The renderer is Mitsuba 3 only. Never add or swap in a tool that
they do not name. If you think a record is wrong, write a new one with status proposed and go on with the agreed one.

## Added: the documents are the plan. Follow them and keep them true
Before you design your part, read what they say about it, and build that:
- docs/decisions (MADR records), docs/architecture/arc42.md, overview.md, program-flow.md, flows.md, data-and-files.md, file-formats.md
- the LikeC4 map: docs/architecture/map/*.c4 (search it for your part: its functions, the calls between them, and which process runs them)
- docs/modules (functions, commands, records, errors, by name), docs/interfaces (gui.md, naming.md, cli-python-config.md, mockup-map.md)
- your pages in docs/components, docs/tools, docs/inventories, and your tests in docs/testing/cases
Use their names for functions, commands, items, files, and folders. Where your code differs, either change the code, or say why, change docs/modules/source
and run build_modules.py (it writes the map too). In your report, give a table: each planned function, command, and window of your part, and built, partly,
or not built. A difference in a tool, a language, or a promise to the user is a new record with status proposed, never a silent change.

## Added: every tool can be swapped (decisions 0005, 0008, 0009)
FEBio is only the first solver. A tool fills one or more jobs: solver (of named kinds of physics), mesher, renderer, sound method, equation solver, result viewer.
- Each job is one small C++ interface in adapters/contract. Solver: what physics it can do, its feature list, check a study, prepare its files, start, read
  progress, stop, go on, read results into our own result form. The builder of the engine writes this interface first, commits it early, and moves FEBio onto it.
- Core, engine, study schema, window, command line, and Python know jobs, never the name of a tool. Choices such as "febio" or "ftetwild" come from the
  registered adapters. Only adapters/TOOL, the list where adapters register, a setting's standard value, and tests may name a tool. ParaView's libraries
  in the window's results view are the agreed exception (decision 0006).
- What belongs to the study is in our words (parts, regions, materials, conditions, steps, saved intervals). What only one tool has goes in a section with that
  tool's name. When the user changes the tool, our part stays, and a clear list says what the new tool cannot do or has no value for.
- A test searches the code for tool names outside the allowed places and fails if one is found. A second test runs the shared end-to-end path with a small
  stand-in solver and mesher made for tests, to prove that nothing else must change.

## Added: your tests
docs/testing/cases/every-part-works.md has 46 new tests that the platform itself works. The owner asked for tests of almost everything. Write yours with
the code, give each its ID, and prefer tests that go through the program's or the tool's own list, so that new features are tested by themselves.
- Command line and Python: CORE-130 to 133, 135; GUI-133; MESH-131; SET-130; OPEN-130
- Engine: RUN-130 to 132; TOOL-130, 131, 133
- FEBio set-up: GEO-130 to 132; ADP-130 to 136; GUI-131 for its forms
- Flow: FLOW-130 to 132; RUN-133, 134 for its results
- Rendering and sound: LGT-130 to 133; SND-130 to 132
Each builder also does its own share of CORE-130, GUI-130, RUN-130, TOOL-132, and TOOL-133. Plant one fault in each important piece and see that a test finds it.
In your report, list every test of yours: passes, fails, or not written. The solver and mesher interface is in adapters/contract on the main branch.

## Added: check for drift
Before your report, merge the main branch and run `python3 tests/check_plan.py`. It must pass. Take lines out of KNOWN that you made untrue. Never add
one without telling the lead. Python that runs inside a tool says so at its top with the words "Runs inside". Then follow the skill
.claude/skills/check-plan/SKILL.md for your own part, and put what you found in your report.

## Added: one study form for every physics
validation::Study::setup (core/validation/setup.*, owned by the FEBio set-up builder): parts, regions, materials, curves, conditions, steps, outputs with
saved intervals, sections by tool name. Flow adds its space and fluid as a block. Solver::features() says how a study can use each feature; forms are built from
it. SolverResults: moments, optional cells, tables. On disk: one .vtu for each moment and result.pvd. Old study files keep working.
