"""Turns the Qt Designer files in this folder into pictures and one clickable page.

    pip install PySide6==6.12.1 pillow
    QT_QPA_PLATFORM=offscreen python build_mockup.py

The page is made from the drawn windows, so it cannot differ from the .ui files.
"""
import json
import os
import re
from pathlib import Path

os.environ.setdefault("QT_QPA_PLATFORM", "offscreen")
os.environ["QT_SCALE_FACTOR"] = "2"
from PySide6.QtCore import QDir, QPoint, QRect, Qt
from PySide6.QtUiTools import QUiLoader
from PySide6.QtWidgets import (QApplication, QDockWidget, QScrollArea, QTableWidget, QTabBar,
                               QTabWidget, QTreeWidget, QWidget)
from PIL import Image

HERE = Path(__file__).parent
os.chdir(HERE)
OUT = HERE / "screens"
OUT.mkdir(exist_ok=True)
DIALOGS = {"start": "start.ui", "tools": "tool_manager.ui", "jobs": "jobs_and_clusters.ui",
           "material": "material_editor.ui", "equation": "equation_editor.ui",
           "circuit": "circuit_editor.ui", "rawfile": "raw_file.ui", "fitting": "fitting.ui",
           "settings": "settings.ui"}
# dark colour -> light colour, so both themes come from one style
LIGHT = {"#2a2d31": "#f4f5f6", "#dfe2e6": "#1d2125", "#212428": "#e4e7ea", "#3a4048": "#ffffff",
         "#30343a": "#ffffff", "#454b53": "#b4bac1", "#1f2226": "#ffffff", "#4d545d": "#aab1b9",
         "#464d57": "#e9f1f9", "#8b9199": "#6d747c", "#24272c": "#f3f5f7", "#3a3f46": "#c9ced4",
         "#31353b": "#dde1e5", "#24507a": "#cfe3f7", "#c3c8ce": "#3b4249", "#b8bdc4": "#4a5159",
         "#a9afb7": "#555c64", "#f0b64d": "#8a5a00", "#4c9be8": "#1f6fb8"}


def restyle(widget, theme):
    """The .ui files hold the dark theme. The light one swaps each colour."""
    style = widget.styleSheet()
    if theme == "light":
        keep = "QPushButton[main"
        lines = []
        for line in style.split("\n"):
            if not line.startswith(keep):
                line = line.replace("color: #ffffff", "color: #1d2125")
            line = re.sub(r"#[0-9a-f]{6}\b", lambda m: LIGHT.get(m.group(), m.group()), line)
            lines.append(line)
        style = "\n".join(lines)
    widget.setStyleSheet(style)


def tidy(window):
    for tree in window.findChildren(QTreeWidget):
        tree.expandAll()
        if tree.objectName() == "outline":
            found = tree.findItems("Biceps", Qt.MatchExactly | Qt.MatchRecursive)
            tree.setCurrentItem(found[0])
    for table in window.findChildren(QTableWidget):
        table.setCurrentCell(0, 0)


def save(widget, name):
    app.processEvents()
    png = OUT / f"{name}.png"
    widget.grab().save(str(png))
    Image.open(png).convert("RGB").save(OUT / f"{name}.webp", quality=88, method=6)
    png.unlink()


def box(widget, root, rect=None):
    rect = rect or widget.rect()
    corner = widget.mapTo(root, rect.topLeft())
    area = QRect(corner, rect.size())
    parent = widget.parentWidget()
    while parent and parent is not root.parentWidget():
        area = area.intersected(QRect(parent.mapTo(root, QPoint(0, 0)), parent.size()))
        if parent is root:
            break
        parent = parent.parentWidget()
    return [area.x(), area.y(), area.width(), area.height()]


def spots(root, skip=None):
    found = []
    for w in root.findChildren(QWidget):
        if not w.isVisibleTo(root) or (skip and (w is skip or skip.isAncestorOf(w))):
            continue
        if isinstance(w, QTabBar):
            kind = {"pages": "page", "lower": "lower"}.get(w.parentWidget().objectName())
            for i in range(w.count()) if kind else []:
                found.append({"box": box(w, root, w.tabRect(i)), "name": w.tabText(i), "go": f"{kind}:{i}"})
            continue
        go = w.property("opens")
        if w.objectName().startswith("close"):
            go = "close"
        if not (w.toolTip() or go):
            continue
        text = w.property("text") if isinstance(w.property("text"), str) else ""
        text = w.property("title") or w.property("currentText") or text.split("\n")[0]
        text = text or w.property("placeholderText") or {"QTreeWidget": "List", "QTableWidget": "Table",
               "QLabel": "View", "QSlider": "Slider", "QPlainTextEdit": "Text", "QListWidget": "List"}.get(
               type(w).__name__, "")
        area = box(w, root)
        if area[2] > 4 and area[3] > 4:
            found.append({"box": area, "name": text, "tip": w.toolTip(), "uses": w.property("uses") or "",
                          "req": w.property("req") or "", "go": f"open:{go}" if go and go != "close" else go or ""})
    return sorted(found, key=lambda s: -s["box"][2] * s["box"][3])


app = QApplication([])
app.setStyle("Fusion")
loader = QUiLoader()
loader.setWorkingDirectory(QDir(str(HERE)))
data = {"pages": [], "lower": [], "menus": [], "dialogs": {}}

for theme in ("dark", "light"):
    main = loader.load(str(HERE / "main_window.ui"))
    restyle(main, theme)
    dock = main.findChild(QDockWidget, "dockLower")
    main.setCorner(Qt.BottomLeftCorner, Qt.LeftDockWidgetArea)
    main.statusBar().showMessage("Sample data. Nothing is being simulated.        Select a part to see its settings")
    main.resize(1440, 900)
    main.show()
    tidy(main)
    main.menuBar().setFocus()
    pages, lower = main.findChild(QTabWidget, "pages"), main.findChild(QTabWidget, "lower")
    lower.setCurrentIndex(0)
    for i in range(pages.count()):
        pages.setCurrentIndex(i)
        app.processEvents()
        panel = pages.currentWidget().findChild(QScrollArea)
        save(main, f"page-{i}-{theme}")
        if theme == "dark":
            found = [s for s in spots(main, dock) if s["box"][0] < box(panel, main)[0] or s["box"][1] < box(panel, main)[1]]
            data["pages"].append({"name": pages.tabText(i), "spots": found})
        # the whole settings panel, so that the page can scroll it
        inner = panel.widget()
        view = box(panel.viewport(), main)
        save(inner, f"details-{i}-{theme}")
        if theme == "dark":
            data["pages"][i]["details"] = {"box": view, "size": [inner.width(), inner.height()], "spots": spots(inner)}
    for i in range(lower.count()):
        lower.setCurrentIndex(i)
        app.processEvents()
        save(dock, f"lower-{i}-{theme}")
        if theme == "dark":
            data["lower"].append({"name": lower.tabText(i), "spots": spots(dock)})
            data["lowerBox"] = box(dock, main)
    for i, action in enumerate(main.menuBar().actions()):
        menu = action.menu()
        menu.setStyleSheet(main.styleSheet())
        menu.ensurePolished()
        menu.resize(menu.sizeHint())
        save(menu, f"menu-{i}-{theme}")
        if theme == "dark":
            area = main.menuBar().actionGeometry(action)
            items = [{"box": menu.actionGeometry(a).getRect(), "name": a.text(),
                      "go": f"open:{a.property('opens')}" if a.property("opens") else ""}
                     for a in menu.actions() if not a.isSeparator()]
            data["menus"].append({"name": action.text(), "at": box(main.menuBar(), main, area),
                                  "size": [menu.width(), menu.height()], "spots": items})
    data["size"] = [main.width(), main.height()]
    for key, file in DIALOGS.items():
        dialog = loader.load(str(HERE / file))
        restyle(dialog, theme)
        dialog.show()
        tidy(dialog)
        save(dialog, f"{key}-{theme}")
        if theme == "dark":
            data["dialogs"][key] = {"name": dialog.windowTitle(), "size": [dialog.width(), dialog.height()],
                                    "spots": spots(dialog)}

template = (HERE / "page_template.html").read_text()
(HERE / "index.html").write_text(template.replace("/*DATA*/null", json.dumps(data, ensure_ascii=False)))
print(len(list(OUT.glob("*.webp"))), "pictures and index.html written")
