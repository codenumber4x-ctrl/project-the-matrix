"""Asks ParaView for all it can do, and writes catalogue.json. Runs inside ParaView's own Python:
pvpython --force-offscreen-rendering list_features.py catalogue.json"""

import json
import sys

import paraview
from paraview import servermanager, simple  # noqa: F401  (simple starts the connection)

# ParaView's own groups, and what one of their members is called
GROUPS = {
    "sources": "source", "filters": "filter", "writers": "writer", "exporters": "exporter",
    "representations": "representation", "views": "view",
}  # fmt: skip
# These run Python that the user gives, which can do anything to the computer.
RUNS_CODE = ("Programmable", "Python")


def one_line(documentation, short: bool) -> str:
    if documentation is None:
        return ""
    text = documentation.GetShortHelp() if short else documentation.GetDescription()
    return " ".join((text or "").split())


def python_name(proxy, name: str) -> str:
    """The name in ParaView's traces and manual, such as Cone for ConeSource."""
    return paraview.make_name_valid(proxy.GetXMLLabel() or name)


def limits_and_choices(prop) -> dict:
    found = {}
    domains = prop.NewDomainIterator()
    domains.Begin()
    while not domains.IsAtEnd():
        domain = domains.GetDomain()
        kind = domain.GetClassName()
        if kind == "vtkSMBooleanDomain":
            found["type"] = "flag"
        elif kind == "vtkSMEnumerationDomain":
            found["type"] = "choice"
            found["choices"] = [domain.GetEntryText(i) for i in range(domain.GetNumberOfEntries())]
        elif kind == "vtkSMProxyListDomain":
            found["type"] = "part"
            names = [domain.GetProxyName(i) for i in range(domain.GetNumberOfProxyTypes())]
            groups = [domain.GetProxyGroup(i) for i in range(domain.GetNumberOfProxyTypes())]
            manager = servermanager.ProxyManager().SMProxyManager
            found["choices"] = [
                python_name(part, name) for group, name in zip(groups, names, strict=True)
                if (part := manager.GetPrototypeProxy(group, name))
            ]  # fmt: skip
        elif kind == "vtkSMArrayListDomain":
            found["type"] = "field"
        elif kind == "vtkSMFileListDomain":
            found["type"] = "path"
        elif kind in ("vtkSMDoubleRangeDomain", "vtkSMIntRangeDomain"):
            low = domain.GetMinimum(0) if domain.GetMinimumExists(0) else None
            high = domain.GetMaximum(0) if domain.GetMaximumExists(0) else None
            parts = [f">= {low:g}"] if low is not None else []
            parts += [f"<= {high:g}"] if high is not None else []
            if parts:
                found["limits"] = " and ".join(parts)
        domains.Next()
    return found


def setting(key: str, prop) -> dict | None:
    if prop.GetInformationOnly() or prop.GetIsInternal():
        return None
    kinds = {"vtkSMIntVectorProperty": "whole", "vtkSMDoubleVectorProperty": "number", "vtkSMIdTypeVectorProperty": "whole",
             "vtkSMStringVectorProperty": "text", "vtkSMInputProperty": "input", "vtkSMProxyProperty": "part"}  # fmt: skip
    found = {"name": paraview.make_name_valid(prop.GetXMLLabel() or key), "type": kinds.get(prop.GetClassName(), "other")}
    count = prop.GetNumberOfElements() if hasattr(prop, "GetNumberOfElements") else 0
    if hasattr(prop, "GetElement") and count:
        values = [prop.GetElement(i) for i in range(count)]
        found["standard"] = values[0] if count == 1 else values
        if count > 1:
            found["size"] = count
    else:
        found["standard"] = None
    found |= limits_and_choices(prop)
    if found["type"] == "flag" and count == 1:
        found["standard"] = bool(found["standard"])
    if key != found["name"]:
        found["also"] = key
    if text := one_line(prop.GetDocumentation(), short=False):
        found["help"] = text
    return found


def settings_of(proxy) -> list[dict]:
    found = {}
    keys = proxy.NewPropertyIterator()
    keys.Begin()
    while not keys.IsAtEnd():
        if one := setting(keys.GetKey(), keys.GetProperty()):
            found.setdefault(one["name"], one)
        keys.Next()
    return list(found.values())


def endings_of(proxy) -> str:
    """Which files a reader or writer is for, such as "vtu"."""
    hints = proxy.GetHints()
    for tag in ("ReaderFactory", "WriterFactory", "ExporterFactory"):
        if hints and (hint := hints.FindNestedElementByName(tag)):
            return hint.GetAttribute("extensions") or ""
    return ""


def features() -> list[dict]:
    manager = servermanager.ProxyManager().SMProxyManager
    found = []
    for group, kind in GROUPS.items():
        names = manager.GetProxyDefinitionManager().NewSingleGroupIterator(group)
        names.InitTraversal()
        seen = set()
        while not names.IsDoneWithTraversal():
            name = names.GetProxyName()
            names.GoToNextItem()
            proxy = manager.GetPrototypeProxy(group, name)
            if name in seen or proxy is None:
                continue
            seen.add(name)
            endings = endings_of(proxy)
            is_reader = group == "sources" and (bool(endings) or "Reader" in name)
            one = {"name": python_name(proxy, name), "also": name, "kind": "reader" if is_reader else kind, "group": group,
                   "help": one_line(proxy.GetDocumentation(), short=True) or one_line(proxy.GetDocumentation(), short=False),
                   "settings": settings_of(proxy)}  # fmt: skip
            if endings:
                one["endings"] = endings
            if any(word in name for word in RUNS_CODE):
                one["asks"] = "It runs Python code that you give, which can change any file"
            found.append(one)
    return found


if __name__ == "__main__":
    answer = {"tool": "paraview", "version": paraview.__version__, "features": features()}
    with open(sys.argv[1], "w", encoding="utf-8") as file:
        json.dump(answer, file, allow_nan=False)
