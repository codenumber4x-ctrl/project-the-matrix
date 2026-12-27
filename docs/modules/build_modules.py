#!/usr/bin/env python3
"""Planning tool, not product code. Reads source/*.yaml, checks it, and writes the module
pages of the manual and the parts file of the LikeC4 map, so both always agree.

    python docs/modules/build_modules.py           write
    python docs/modules/build_modules.py --check   only check that nothing is out of date
"""
import json, re, sys
from pathlib import Path
import yaml

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
MAP = HERE.parent / "architecture" / "map"
problems, out = [], {}
load = lambda name: yaml.safe_load((HERE / "source" / name).read_text())

# ---- read
programs, modules, functions = [], {}, {}
for path in sorted((HERE / "source").glob("[0-9]*.yaml")):
    program = yaml.safe_load(path.read_text())
    programs.append(program)
    for key, module in program["modules"].items():
        if key in modules: problems.append(f"module name used twice: {key}")
        module.update(program=program["id"], key=key, items=[])
        modules[key] = module
        for line in module["functions"]:
            # a bar between spaces separates the four columns
            cells = [c.strip() for c in re.split(r"(?<= )\|(?= |$)", line)] + ["", ""]
            sign, does, calls, errors = cells[:4]
            name = sign.split("(")[0]
            f = dict(name=name, sign=sign, does=does, module=key, by=[],
                     calls=[c.strip() for c in calls.split(",") if c.strip()],
                     errors=[e.strip() for e in errors.split(",") if e.strip()])
            if f"{key}.{name}" in functions: problems.append(f"function twice: {key}.{name}")
            functions[f"{key}.{name}"] = f
            module["items"].append(f)
data, errors, commands = load("data.yaml"), load("errors.yaml"), load("commands.yaml")
text = lambda t: str(t).replace("|", "\\|")

# ---- check
for ident, f in functions.items():
    for call in f["calls"]:
        if call in functions: functions[call]["by"].append(ident)
        else: problems.append(f"{ident} calls {call}, which does not exist")
    problems += [f"{ident}: unknown error {e}" for e in f["errors"] if e not in errors]
for key, m in modules.items():  # what an adapter does when the contract is called
    for general, own in (m.get("fills") or {}).items():
        if f"contract.{general}" in functions and f"{key}.{own}" in functions:
            functions[f"{key}.{own}"]["by"].append(f"contract.{general}")
        else: problems.append(f"{key}: {general} or {own} does not exist")
known = set(data["records"]) | {n for names in data["simple"].values() for n in names}
def types(words, where):
    for word in set(re.findall(r"\b[A-Z][A-Za-z]+\b", re.sub(r'"[^"]*"', "", words))):
        if word not in known and word not in {"Available", "Tested", "Validated", "SA", "RA", "PC", "Hz", "N", "None"}:
            problems.append(f"{where}: type {word} is not described")
for ident, f in functions.items(): types(f["sign"], ident)
for name, record in data["records"].items():
    if set(record) != {"does", "file", "fields"}: problems.append(f"record {name}: {sorted(record)}")
    types(record["fields"], name)
rows, shown = [], {}
for group, lines in commands["groups"].items():
    for line in lines:
        cells = [c.strip() for c in line.split(" | ")]
        if len(cells) != 7: problems.append(f"command line has {len(cells)} parts: {line[:50]}"); continue
        calls = [c.strip() for c in cells[6].split(",")]
        problems += [f"command {cells[0]}: {c} does not exist" for c in calls if c not in functions]
        for c in calls:
            if c in functions: functions[c]["by"].append("command " + cells[0].split(",")[0])
        rows.append((group, cells, calls))
        for w in cells[5].split(","): shown.setdefault(w.strip(), []).append((cells[0], calls))
programs_by = {p["id"]: p for p in programs}
problems += [f"control {k}: {c} does not exist" for k, v in commands["controls"].items() for c in v if c not in functions]
for calls, windows in commands["windows_without_command"].items():
    for w in windows: shown.setdefault(w, []).append(("none, it only shows or changes the user's own settings", [c.strip() for c in calls.split(",")]))
for code, (_, _, window, _) in errors.items():
    if window: shown.setdefault(window, []).append((f"none, it opens on error {code}", ["problems.show_error"]))
mock = json.loads((ROOT / "design/gui/mockup.json").read_text())
names = {i["key"]: i["name"] for g in mock["windows"] for i in g["items"]}
problems += [f"window {w} has no function" for w in names if w not in shown]
problems += [f"window {w} is not in the mockup" for w in shown if w not in names and w != "main"]
wanted = set(re.findall(r":id: (REQ-[A-Z]+-\d+)", (HERE.parent / "requirements/user-journey.md").read_text()))
covered = {r for m in modules.values() for r in m["req"]}
problems += [f"{r} has no module" for r in sorted(wanted - covered)] + [f"{r} does not exist" for r in sorted(covered - wanted)]
# The window, command line, and Python are started by people. Everything else needs a caller.
starts = {"serve_jobs", "serve", "list_commands", "subscribe"}
people = {"desktop", "cli", "python"}
problems += [f"nothing calls {i}" for i, f in functions.items() if not f["by"] and f["name"] not in starts and modules[f["module"]]["program"] not in people]

# The core must not depend on what is built on top of it. Only its link reaches the geometry worker.
problems += [f"core must not call {c} from {i}" for i, f in functions.items() if modules[f["module"]]["program"] == "core" and f["module"] != "geometry_link"
             for c in f["calls"] if c in functions and modules[c.split(".")[0]]["program"] != "core"]

# ---- pages
NOTE = "<!-- Written by build_modules.py from source/. Change the source, not this page. -->\n"
where = {k: f"{m['program']}.md#{k.replace('_', '-')}" for k, m in modules.items()}
def link(ident):
    return f"[`{ident}`]({where[ident.split('.')[0]]})" if ident in functions else f"`{ident}`"
for p in programs:
    o = [NOTE, f"# {p['title']}", "", p["does"], "", "| | |", "|---|---|", f"| Runs | {p['process'] if p['kind']=='library' else 'As its own process, `'+p['process']+'`'} |",
         f"| Folder | `{p['folder']}/` |", f"| Written in | {p['language']} |", f"| Modules | {len(p['modules'])} |",
         f"| Functions | {sum(len(m['items']) for m in p['modules'].values())} |", ""]
    for key, m in p["modules"].items():
        o += [f"({key.replace('_','-')})=", f"## {m['title']}: `{key}`", "", m["does"], "",
              "**Files:** " + ", ".join(f"`{x}`" for x in m["files"]) + "  "]
        if m.get("native"): o.append("**Uses these parts of the tool:** " + "; ".join(m["native"]) + "  ")
        o += ["**For:** " + ", ".join(f"{{need}}`{r}`" for r in m["req"]), "", "| Function | Does | Calls | Errors |", "|---|---|---|---|"]
        for f in m["items"]:
            o.append(f"| `{text(f['sign'])}` | {text(f['does'])} | {', '.join(link(c) for c in f['calls'])} | {', '.join(f['errors'])} |")
        if m.get("fills"): o += ["", "**Carries out these calls of the [contract](adapters.md#contract):** " + ", ".join(f"`{g}` with `{own}`" for g, own in m["fills"].items())]
        users = sorted({b.split('.')[0] for f in m["items"] for b in f["by"] if "." in b} - {key})
        if users: o += ["", "**Used by:** " + ", ".join(f"[{u}]({where[u]})" for u in users)]
        o.append("")
    out[HERE / f"{p['id']}.md"] = "\n".join(o)
o = [NOTE, "# Commands", "", "Every action, and how to reach it in all three ways. The names of commands are proposals.", ""]
last = None
for group, c, calls in rows:
    if group != last: o += ["", f"## {group}", "", "| Command | Inputs | Way back | Command line | Python | Windows | Functions |", "|---|---|---|---|---|---|---|"]; last = group
    o.append(f"| `{c[0]}` | {c[1]} | {c[2]} | `{text(c[3])}` | `{text(c[4])}` | " + ", ".join(names.get(w.strip(), "Main window") for w in c[5].split(",")) + f" | {', '.join(link(x) for x in calls)} |")
out[HERE / "commands.md"] = "\n".join(o) + "\n"
o = [NOTE, "# Data records", "", "What passes between modules, and where it is kept. Every value with a physical meaning is a", "`Quantity`, so its unit travels with it.", ""]
for name, r in data["records"].items():
    o += [f"## {name}", "", f"{r['does']}. **Kept in:** {r['file']}", "", "| Field | Type |", "|---|---|"]
    for field in re.split(r", (?=\w+ [A-Za-z])(?![^\[]*\])", r["fields"]):
        a, b = field.split(" ", 1); o.append(f"| `{a}` | `{text(b)}` |")
    o.append("")
o += ["## Short names", "", "| Kind | Names |", "|---|---|"] + [f"| {k} | {', '.join(f'`{x}`' for x in v)} |" for k, v in data["simple"].items()]
out[HERE / "data.md"] = "\n".join(o) + "\n"
o = [NOTE, "# Errors", "", "Each fault has one code, the same in the window, command line, and Python.", "", "| Code | Meaning | Exit code | Window | First next step | Raised by |", "|---|---|---|---|---|---|"]
for code, (what, number, window, step) in errors.items():
    by = [i for i, f in functions.items() if code in f["errors"]]
    if not by: problems.append(f"{code} is never raised")
    o.append(f"| `{code}` | {what} | {number} | {names.get(window, '')} | {step} | {', '.join(link(i) for i in by)} |")
out[HERE / "errors.md"] = "\n".join(o) + "\n"
o = [NOTE, "# Windows and their functions", "", f"All {len(names)} windows of the [mockup](../interfaces/mockup-map.md), and what runs behind each.", "", "| Window | Command | Functions |", "|---|---|---|"]
for w, n in names.items():
    o.append(f"| {n} | {', '.join(dict.fromkeys(a for a, _ in shown.get(w, [])))} | {', '.join(dict.fromkeys(link(c) for _, cs in shown.get(w, []) for c in cs))} |")
out[HERE / "windows.md"] = "\n".join(o) + "\n"
total = len(functions)
links = sum(len(f["calls"]) for f in functions.values())
o = [NOTE, "# Modules, from top to bottom", "", "The whole program as it will be coded: every module, its files, its functions with inputs and",
     "outputs, what each one calls, and what can go wrong. Names are proposals until the code exists.", "", "| Program or library | Runs | Folder | Modules | Functions |", "|---|---|---|---|---|"]
for p in programs: o.append(f"| [{p['title']}]({p['id']}.md) | {p['process']} | `{p['folder']}/` | {len(p['modules'])} | {sum(len(m['items']) for m in p['modules'].values())} |")
o += [f"| **Total** | | | **{len(modules)}** | **{total}** |", "", "| Also | Holds |", "|---|---|", f"| [Commands](commands.md) | {len(rows)} actions, each from the window, command line, and Python |",
      f"| [Data records](data.md) | {len(data['records'])} records with every field, and where they are kept |", f"| [Errors](errors.md) | {len(errors)} codes, who raises them, and what to do |",
      f"| [Windows](windows.md) | {len(names)} mockup windows, and the functions behind each |", "",
      "The [system map](../architecture/system-map.md) draws the same functions and their calls.", "",
      "## Who calls whom", "", "An arrow means that at least one function calls another.", "", "```mermaid", "flowchart TD"]
o += [f'  {p["id"]}["{p["title"]}"]' for p in programs]
o += [f"  {a} --> {b}" for a, b in sorted({(modules[f['module']]["program"], modules[c.split('.')[0]]["program"]) for f in functions.values() for c in f["calls"] if c in functions}) if a != b]
o += ["```", "", "## Change it", "", "Edit the files in `docs/modules/source/`, then run:", "", "```bash", ".venv-docs/bin/python docs/modules/build_modules.py", "```", "",
      "It stops if a function calls something that does not exist, a data type is not described, a", "window or requirement has no function, or an error is never raised. Then it writes these pages", "and `docs/architecture/map/platform.c4`.", "",
      "```{toctree}", ":maxdepth: 1", ":hidden:", ""] + [p["id"] for p in programs] + ["commands", "data", "errors", "windows", "```", ""]
out[HERE / "index.md"] = "\n".join(o)

# ---- map
tools, group = {}, ""
for line in (MAP / "tools.c4").read_text().split("\n"):
    a = re.match(r"\s+(\w+) = (group|tool) ", line)
    if a and a[2] == "group": group = a[1]
    elif a: tools[a[1]] = f"{group}.{a[1]}"
q = lambda t: "'" + str(t).replace("\\", "").replace("'", "\\'") + "'"
full = lambda ident: "matrix." + modules[ident.split(".")[0]]["program"] + "." + ident.split(".")[0] + ("." + ident.split(".")[1] if "." in ident else "")
o = ["// Written by docs/modules/build_modules.py. Change docs/modules/source/, not this file.", "model {", "  extend matrix {"]
for p in programs:
    o += [f"    {p['id']} = {p['kind']} {q(p['title'])} {{", f"      technology {q(p['language'])}", f"      description {q(p['does'])}", f"      metadata {{ folder {q(p['folder'])} runs {q(p['process'])} }}"]
    for key, m in p["modules"].items():
        o += [f"      {key} = component {q(m['title'])} {{", f"        description {q(m['does'])}", f"        metadata {{ files {q(', '.join(m['files']))} requirements {q(', '.join(m['req']))} }}"]
        for f in m["items"]:
            sign = f["sign"].replace("->", "gives")
            o.append(f"        {f['name']} = func {q(f['name'] + '()')} {{ description {q(f['does'])} metadata {{ signature {q(sign)}" + (f" errors {q(', '.join(f['errors']))}" if f["errors"] else "") + " } }")
        o.append("      }")
    o.append("    }")
o += ["  }", "", "  // Calls between functions"]
separate = {p["id"] for p in programs if p["kind"] == "program"}
def kind(a, b):  # a call into another process goes over gRPC
    a, b = (modules[x.split(".")[0]]["program"] for x in (a, b))
    return "rpc" if a != b and b in separate else "calls"
o += [f"  {full(i)} -[{kind(i, c)}]-> {full(c)}" for i, f in functions.items() for c in f["calls"] if c in functions]
for key, m in modules.items():
    o += [f"  {full(key)} -[calls]-> {full(s)} 'is carried out by'" for s in m.get("serves", [])]
    o += [f"  {full('contract.' + g)} -[calls]-> {full(key + '.' + own)} 'for {key}'" for g, own in (m.get("fills") or {}).items()]
    for tool in m.get("uses", []):
        if tool not in tools: problems.append(f"{key} uses {tool}, which is not in tools.c4"); continue
        o.append(f"  {full(key)} -[{'files' if m.get('separate') else 'calls'}]-> {tools[tool]} {q((m.get('native') or ['uses'])[0])}")
o += ["}"]
out[MAP / "platform.c4"] = "\n".join(o) + "\n"
o = ["// Written by docs/modules/build_modules.py. One picture for each program, and one for each module.", "views '3. Inside each program' {"]
groups = "t_solve t_sense t_shape t_view t_run".split()
for p in programs:
    o += [f"  view in_{p['id']} of matrix.{p['id']} {{", f"    title {q(p['title'])}", "    include *", "    include " + ", ".join(f"matrix.{p['id']}.* -> {g}.*" for g in groups), "  }"]
o += ["}", "", "views '4. Functions and what they call' {"]
for key, m in modules.items():
    far = sorted({full(c) for f in m["items"] for c in f["calls"] if c in functions and not c.startswith(key + ".")})
    near = sorted({full(b) for f in m["items"] for b in f["by"] if "." in b and not b.startswith(key + ".")})
    o += [f"  view fn_{key} of {full(key)} {{", f"    title {q([p['title'] for p in programs if p['id'] == m['program']][0] + ': ' + m['title'])}", f"    description {q(m['does'])}", "    include *"]
    seen = far + (near if len(near) <= 14 else sorted({n.rsplit(".", 1)[0] for n in near}))
    if seen: o.append("    include " + ", ".join(sorted(set(seen) | {n.rsplit(".", 1)[0] for n in seen if n.count(".") == 3})))
    o.append("  }")
o.append("}")
out[MAP / "views-parts.c4"] = "\n".join(o) + "\n"
# ---- mockup: which functions run behind each window
ways = {c[0]: [c[3], c[4]] for _, c, _ in rows}
behind = {
    "windows": {w: {"commands": list(dict.fromkeys(a for a, _ in v)), "functions": list(dict.fromkeys(c for _, cs in v for c in cs))} for w, v in shown.items()},
    "controls": commands["controls"], "commands": ways,
    "functions": {i: [f["sign"], f["does"], f["calls"], f["errors"], programs_by[modules[f["module"]]["program"]]["folder"] + "/" + modules[f["module"]]["files"][0]] for i, f in functions.items()}}
out[ROOT / "design/gui/functions.json"] = json.dumps(behind, ensure_ascii=False, indent=1) + "\n"

if problems: print("\n".join(problems)); sys.exit(f"{len(problems)} problems, nothing written")
old = [str(p.relative_to(ROOT)) for p, t in out.items() if not p.exists() or p.read_text() != t]
if "--check" in sys.argv: sys.exit("Out of date: " + ", ".join(old) if old else 0)
for p, t in out.items(): p.write_text(t)
print(f"{len(programs)} programs and libraries, {len(modules)} modules, {total} functions, {links} calls, {len(data['records'])} records, {len(rows)} commands, {len(errors)} errors, {len(names)} windows")
