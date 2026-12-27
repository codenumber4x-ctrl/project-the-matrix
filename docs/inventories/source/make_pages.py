"""Writes the feature pages from febio.jsonl (dump_febio.cpp) and pv.json (list_paraview.py).

    python make_pages.py plain.jsonl fill_a.jsonl fill_b.jsonl pv.json ..

The FEBio list is made three times: plainly, then twice with GLIBC_TUNABLES=glibc.malloc.tcache_count=0 and
MALLOC_PERTURB_=85, then =170. That fills new memory with
two different patterns, so a "default" that differs was never set by FEBio at all.
"""
import collections
import json
import sys

febio_file, *filled_files, pv_file, out = sys.argv[1:]
rows = [json.loads(line) for line in open(febio_file)]
filled = [{r["pi"]: r for r in map(json.loads, open(f)) if "pi" in r} for f in filled_files]
classes = [r for r in rows if "cls" in r]
made = {r["pi"]: r for r in rows if "pi" in r}
unset = 0
for i, m in made.items():
    for k, p in enumerate(m["params"]):
        # a feature missing from a filled run crashed there, so its defaults cannot be trusted
        if any(i not in f or f[i]["params"][k]["d"] != p["d"] for f in filled) and p["t"] in (1, 2, 3):
            p["d"] = None
            unset += 1
SIGN = {1: "> {a}", 2: "≥ {a}", 3: "< {a}", 4: "≤ {a}", 5: "{a} < x < {b}", 6: "{a} ≤ x ≤ {b}",
        7: "{a} < x ≤ {b}", 8: "{a} ≤ x < {b}", 9: "not {a}"}


def clean(text):
    for a, b in (("|", "\\|"), ("<", "&lt;"), ("[", "\\["), ("$", "\\$")):
        text = text.replace(a, b)
    return " ".join(text.split())


def limit(text):
    if not text:
        return ""
    kind, a, b = text.split()
    return SIGN.get(int(kind), "").format(a=a, b=b)


def param(p):
    parts = [x for x in (p["u"], "default not set" if p["d"] is None else f"default {p['d']}" if p["d"] else "", limit(p["r"])) if x]
    return f"`{p['n']}`" + (f" ({clean(', '.join(parts))})" if parts else "")


def section(kinds, title, full=True):
    items = sorted((c for c in classes if c["sup"] in kinds), key=lambda c: (c["mod"], c["name"]))
    text = f"## {title}\n\n{len(items)} features.\n\n"
    if not full:
        groups = collections.defaultdict(list)
        for c in items:
            groups[c["mod"]].append(c["name"])
        return text + "| Module | Names |\n|---|---|\n" + "".join(
            f"| {m} | {', '.join('`' + clean(n) + '`' for n in names)} |\n" for m, names in groups.items()) + "\n"
    text += "| Name in file | Module | Settings | Holds |\n|---|---|---|---|\n"
    for c in items:
        o = made.get(c["i"], {"params": [], "props": []})
        holds = ", ".join(f"`{p['n']}`" + ("" if p["req"] else " (optional)") for p in o["props"])
        text += f"| `{clean(c['name'])}` | {c['mod']} | {'; '.join(map(param, o['params'])) or 'None'} | {holds} |\n"
    return text + "\n"


NOTE = ("This page is produced from FEBio 4.13 itself, by asking it for every registered feature. Do not edit it by\n"
        "hand. Units are FEBio's own symbols: `M` mass, `L` length, `t` time, `T` temperature, `P` pressure, `F` force,\n"
        "`n` amount, `d` degrees, `r` radians. \"Default not set\" means FEBio leaves the value undefined, so our adapter must\n"
        "always write it. \"Holds\" lists other features that go inside this one.\n\n")
pages = {
    "febio-materials": ("FEBio materials", [
        (["FEMATERIAL_ID"], "Materials", True), (["FEMATERIALPROP_ID"], "Parts of materials: fibres, active force, damage, growth, flow", True),
        (["FEDISCRETEMATERIAL_ID"], "Springs and similar", True)]),
    "febio-conditions": ("FEBio conditions, loads, and contact", [
        (["FEBC_ID"], "Boundary conditions", True), (["FEIC_ID"], "Starting conditions", True), (["FELOAD_ID"], "Loads", True),
        (["FESURFACEINTERACTION_ID"], "Contact", True), (["FENLCONSTRAINT_ID"], "Joints and constraints", True),
        (["FELOADCONTROLLER_ID"], "Curves and controllers", True)]),
    "febio-solving": ("FEBio solving, mesh changes, and outputs", [
        (["FEANALYSIS_ID", "FETASK_ID"], "Kinds of analysis and tasks", True), (["FESOLVER_ID"], "Physics solvers", True),
        (["FELINEARSOLVER_ID", "FEEIGENSOLVER_ID"], "Equation solvers", True), (["FENEWTONSTRATEGY_ID", "FETIMECONTROLLER_ID"], "Iteration and time steps", True),
        (["FESOLIDDOMAIN_ID", "FESHELLDOMAIN_ID", "FEBEAMDOMAIN_ID", "FEDISCRETEDOMAIN_ID"], "Element formulations", True),
        (["FEMESHADAPTOR_ID", "FEMESHADAPTORCRITERION_ID"], "Mesh changes during a run", True),
        (["FEMESHDATAGENERATOR_ID", "FEFUNCTION1D_ID", "FESCALARVALUATOR_ID", "FEVEC3DVALUATOR_ID", "FEMAT3DVALUATOR_ID", "FEMAT3DSVALUATOR_ID"], "Values that vary in space and time", True),
        (["FEPLOTDATA_ID"], "Plot outputs", False),
        (["FELOGELEMDATA_ID", "FELOGNODEDATA_ID", "FELOGFACEDATA_ID", "FELOGDOMAINDATA_ID", "FELOGSURFACEDATA_ID", "FELOGMODELDATA_ID", "FELOGOBJECTDATA_ID", "FELOGNLCONSTRAINTDATA_ID"], "Number outputs", False),
        (["FEDATARECORD_ID", "FESURFACE_ID", "FEGLOBALDATA_ID", "FECALLBACK_ID", "FECLASS_ID", "FESCRIPT_ID"], "Other", True)])}
seen = 0
for name, (title, parts) in pages.items():
    body = f"# {title}\n\n{NOTE}"
    for kinds, head, full in parts:
        body += section(kinds, head, full)
        seen += sum(c["sup"] in kinds for c in classes)
    open(f"{out}/{name}.md", "w").write(body)
assert seen == len(classes), (seen, len(classes))
params = [p for m in made.values() for p in m["params"]]
version, vtk, groups, detail = json.load(open(pv_file))
shown = {g: len(groups[g]) for g in ("sources", "filters", "writers", "views", "representations", "extract_writers")}
body = f"# ParaView features\n\nProduced from ParaView {version} (VTK {vtk}) itself. Do not edit by hand. All of them are\nreachable from the Results page, because the platform is built on ParaView.\n\n"
for g, title in (("sources", "Sources and file readers"), ("filters", "Filters")):
    body += f"## {title}\n\n{len(groups[g])} entries.\n\n| Name in Python | Label | What it does | Settings |\n|---|---|---|---|\n"
    for n in groups[g]:
        d = detail[f"{g}/{n}"]
        body += f"| `{n}` | {clean(d[0] or '')} | {clean(d[1])} | {d[2]} |\n"
    body += "\n"
for g, title in (("writers", "File writers"), ("extract_writers", "Image and data savers"), ("views", "Views"), ("representations", "Ways to draw data")):
    body += f"## {title}\n\n{len(groups[g])} entries: {', '.join('`' + n + '`' for n in groups[g])}\n\n"
open(f"{out}/paraview-features.md", "w").write(body)
print(len(classes), "FEBio features,", len(params), "settings,", sum(bool(p["u"]) for p in params), "with units,",
      sum(bool(p["r"]) for p in params), "with limits,", unset, "without a real default;", shown)
