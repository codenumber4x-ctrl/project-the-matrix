"""Shows the mockup, or turns its Qt Designer files into pictures and one clickable page.

    python build_mockup.py           makes screens/ and index.html
    python build_mockup.py --show    opens the real windows, so that they can be tried

It only draws. It holds no simulation code. Set-up is described in README.md.
"""
import hashlib
import json
import os
import re
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

SHOW = "--show" in sys.argv
if not SHOW:
    os.environ.setdefault("QT_QPA_PLATFORM", "offscreen")
    os.environ["QT_SCALE_FACTOR"] = "1.5"
from PySide6.QtCore import QDir, QPoint, QRect, Qt, qInstallMessageHandler
from PIL import Image
from PySide6.QtGui import QAction, QImage
from PySide6.QtUiTools import QUiLoader
from PySide6.QtWidgets import (QAbstractButton, QApplication, QDockWidget, QLabel, QScrollArea,
                               QTableWidget, QTabBar, QTabWidget, QTreeWidget, QWidget)

HERE = Path(__file__).resolve().parent
OUT = HERE / "screens"
PLAN = json.loads((HERE / "mockup.json").read_text())
WINDOWS = {w["key"]: w for g in PLAN["windows"] for w in g["items"]}
# dark colour -> light colour, so both themes come from one style
LIGHT = {"#2a2d31": "#f4f5f6", "#dfe2e6": "#1d2125", "#212428": "#e4e7ea", "#3a4048": "#ffffff",
         "#30343a": "#ffffff", "#454b53": "#b4bac1", "#1f2226": "#ffffff", "#4d545d": "#aab1b9",
         "#464d57": "#e9f1f9", "#8b9199": "#6d747c", "#24272c": "#f3f5f7", "#3a3f46": "#c9ced4",
         "#31353b": "#dde1e5", "#24507a": "#cfe3f7", "#c3c8ce": "#3b4249", "#b8bdc4": "#4a5159",
         "#a9afb7": "#555c64", "#f0b64d": "#8a5a00", "#ff9a8f": "#b3261e", "#4c9be8": "#1f6fb8"}
app = QApplication([])
qInstallMessageHandler(lambda kind, where, text: None if "propagateSizeHints" in text else print(text))
app.setStyle("Fusion")


def load(name):
    path = HERE / name
    loader = QUiLoader()
    # picture names inside the files start from this folder
    loader.setWorkingDirectory(QDir(str(HERE)))
    return loader.load(str(path))


def restyle(widget, theme, text=1):
    style = widget.styleSheet()
    if theme == "light":
        lines = []
        for line in style.split("\n"):
            if not line.startswith("QPushButton[main"):
                line = line.replace("color: #ffffff", "color: #1d2125")
            lines.append(re.sub(r"#[0-9a-f]{6}\b", lambda m: LIGHT.get(m.group(), m.group()), line))
        style = "\n".join(lines)
    if text != 1:
        style = re.sub(r"font-size: (\d+)px", lambda m: f"font-size: {int(m[1]) * text}px", style)
    widget.setStyleSheet(style)


def tidy(window):
    for tree in window.findChildren(QTreeWidget):
        tree.expandAll()
        if tree.objectName() == "outline":
            tree.resizeColumnToContents(0)
            tree.setColumnWidth(0, max(tree.columnWidth(0), 155))
            found = tree.findItems("Biceps", Qt.MatchExactly | Qt.MatchRecursive)
            tree.setCurrentItem(found[0] if found else tree.topLevelItem(0))
    for table in window.findChildren(QTableWidget):
        table.setCurrentCell(0, 0)
        if table.columnCount() > 2:
            table.horizontalHeader().setMinimumSectionSize(40)


def fit_tables(window):
    for table in window.findChildren(QTableWidget):
        header, columns = table.horizontalHeader(), range(table.columnCount())
        if table.horizontalScrollBar().maximum() or any(table.sizeHintForColumn(c) > table.columnWidth(c) for c in columns):
            header.setStretchLastSection(False)
            table.resizeColumnsToContents()
            header.setStretchLastSection(True)


def fit(dialog):
    """Makes pictures fit their place, and wide tables show every column."""
    app.processEvents()
    for label in dialog.findChildren(QLabel):
        picture = label.pixmap()
        if not picture.isNull():
            ratio = dialog.devicePixelRatioF()
            small = picture.scaled(label.size() * ratio, Qt.KeepAspectRatio, Qt.SmoothTransformation)
            small.setDevicePixelRatio(ratio)
            label.setPixmap(small)
    fit_tables(dialog)
    if dialog.focusWidget():
        dialog.focusWidget().clearFocus()


def swap(main, box_name, name):
    layout = main.findChild(QWidget, box_name).layout()
    old = layout.itemAt(layout.count() - 1).widget()
    new = load(f"panels/{name}.ui")
    new.setStyleSheet("")
    layout.replaceWidget(old, new)
    old.setParent(None)
    old.deleteLater()


def show_view(main, page, view):
    """Puts one page, in one state, into the main window."""
    pages = main.findChild(QTabWidget, "pages")
    if view["key"] != "normal" or main.property("changed"):
        new = load(view["file"])
        new.setStyleSheet("")
        old = pages.widget(page)
        pages.removeTab(page)
        old.deleteLater()
        pages.insertTab(page, new, PLAN["pages"][page]["name"])
        main.setProperty("changed", True)
    pages.setCurrentIndex(page)
    if main.property("outline") != view["outline"]:
        swap(main, "outlineBox", "outline-" + view["outline"])
        main.setProperty("outline", view["outline"])
    if main.property("lower") != view["lower"]:
        swap(main, "lowerBox", "lower-" + view["lower"])
        main.setProperty("lower", view["lower"])
    tidy(main)
    main.findChild(QTabWidget, "lower").setCurrentIndex(view["tab"])
    app.processEvents()
    fit_tables(main)
    main.statusBar().showMessage(view["status"] + "        Sample data. Nothing is being simulated.")


def main_window(theme, size=(1440, 900), text=1):
    main = load("main_window.ui")
    restyle(main, theme, text)
    main.setCorner(Qt.BottomLeftCorner, Qt.LeftDockWidgetArea)
    main.setProperty("outline", "arm")
    main.setProperty("lower", "normal")
    if text != 1:
        for part in main.findChildren(QScrollArea) + [main.findChild(QDockWidget, "dockOutline")]:
            part.setMaximumWidth(16777215)
            part.setMinimumWidth(int(part.minimumWidth() * text * 0.8))
    main.resize(*size)
    main.show()
    tidy(main)
    main.menuBar().setFocus()
    return main


# ---------------------------------------------------------------- pictures and page
def box(widget, root, rect=None):
    rect = rect or widget.rect()
    area = QRect(widget.mapTo(root, rect.topLeft()), rect.size())
    parent = widget.parentWidget()
    while parent and widget is not root:
        area = area.intersected(QRect(parent.mapTo(root, QPoint(0, 0)), parent.size()))
        if parent is root:
            break
        parent = parent.parentWidget()
    return [area.x(), area.y(), area.width(), area.height()]


def spots(root, skip=()):
    """Every part that a person can point at, with its true place."""
    found = []
    for w in root.findChildren(QWidget):
        if not w.isVisibleTo(root) or any(w is s or s.isAncestorOf(w) for s in skip):
            continue
        if isinstance(w, QTabBar):
            kind = {"pages": "page", "lower": "lower"}.get(w.parentWidget().objectName())
            for i in range(w.count()) if kind else []:
                found.append({"box": box(w, root, w.tabRect(i)), "name": w.tabText(i), "go": f"{kind}:{i}"})
            continue
        go = "close" if w.objectName().startswith("close") else w.property("opens")
        if not (w.toolTip() or go):
            continue
        name = w.property("text") or w.property("title") or w.property("currentText") or ""
        name = (name if isinstance(name, str) else "").split("\n")[0] or w.property("placeholderText") or {
            "QTreeWidget": "List", "QTableWidget": "Table", "QLabel": "View", "QSlider": "Slider",
            "QPlainTextEdit": "Text", "QListWidget": "List", "QTextBrowser": "Page"}.get(type(w).__name__, "")
        area = box(w, root)
        if area[2] > 4 and area[3] > 4:
            found.append({"box": area, "name": name, "tip": w.toolTip(), "uses": w.property("uses") or "",
                          "req": w.property("req") or "", "go": f"open:{go}" if go and go != "close" else go or ""})
    return sorted(found, key=lambda s: -s["box"][2] * s["box"][3])


seen = {}
writers = ThreadPoolExecutor()
jobs = []


def save(widget, name):
    """Saves a picture once. The same picture under another name is not saved again."""
    app.processEvents()
    shot = widget.grab().toImage().convertToFormat(QImage.Format_RGB888)
    image = Image.frombytes("RGB", (shot.width(), shot.height()), bytes(shot.constBits()), "raw", "RGB",
                            shot.bytesPerLine())
    code = hashlib.sha1(image.tobytes()).hexdigest()
    if code not in seen:
        seen[code] = name
        jobs.append(writers.submit(image.save, OUT / f"{name}.webp", quality=80, method=4))
    return seen[code]


def draw():
    OUT.mkdir(exist_ok=True)
    for old in OUT.glob("*.webp"):
        old.unlink()
    data = {"size": [1440, 900], "pages": [], "lower": {}, "menus": [], "sizes": [],
            "windows": {}, "groups": [[g["group"], [w["key"] for w in g["items"]]] for g in PLAN["windows"]]}
    for theme in ("dark", "light"):
        main = main_window(theme)
        for n, page in enumerate(PLAN["pages"]):
            if theme == "dark":
                data["pages"].append({"name": page["name"], "views": []})
            for v, view in enumerate(page["views"]):
                show_view(main, n, view)
                app.processEvents()
                here = main.findChild(QTabWidget, "pages").currentWidget()
                dock, panel = main.findChild(QDockWidget, "dockLower"), here.findChild(QScrollArea)
                if theme == "dark":
                    data["pages"][n]["views"].append({"name": view["name"], "lower": view["lower"], "tab": view["tab"],
                                                      "img": {}, "roll": None})
                    data["lowerBox"] = box(dock, main)
                item = data["pages"][n]["views"][v]
                item["img"][theme] = save(main, f"{page['key']}-{view['key']}-{theme}")
                inner, port = panel.widget(), panel.viewport()
                long = inner.height() > port.height() + 2
                if theme == "dark":
                    item["spots"] = spots(main, (dock, panel) if long else (dock,))
                    if long:
                        item["roll"] = {"box": box(port, main), "size": [inner.width(), inner.height()],
                                        "spots": spots(inner), "img": {}}
                if long:
                    item["roll"]["img"][theme] = save(inner, f"{page['key']}-{view['key']}-panel-{theme}")
                if view["lower"] not in data["lower"] or theme not in data["lower"][view["lower"]][0]["img"]:
                    tabs = main.findChild(QTabWidget, "lower")
                    kept = data["lower"].setdefault(view["lower"], [])
                    for i in range(tabs.count()):
                        tabs.setCurrentIndex(i)
                        name = save(dock, f"lower-{view['lower']}-{i}-{theme}")
                        if theme == "dark":
                            kept.append({"name": tabs.tabText(i), "img": {}, "spots": spots(dock)})
                        kept[i]["img"][theme] = name
        for i, action in enumerate(main.menuBar().actions()):
            menu = action.menu()
            menu.setStyleSheet(main.styleSheet())
            menu.ensurePolished()
            menu.resize(menu.sizeHint())
            name = save(menu, f"menu-{i}-{theme}")
            if theme == "dark":
                items = [{"box": menu.actionGeometry(a).getRect(), "name": a.text(),
                          "go": f"open:{a.property('opens')}" if a.property("opens") else ""}
                         for a in menu.actions() if not a.isSeparator()]
                data["menus"].append({"name": action.text(), "img": {}, "size": [menu.width(), menu.height()],
                                      "at": box(main.menuBar(), main, main.menuBar().actionGeometry(action)),
                                      "spots": items})
            data["menus"][i]["img"][theme] = name
        main.close()
        for key, window in WINDOWS.items():
            dialog = load(window["file"])
            restyle(dialog, theme)
            dialog.show()
            tidy(dialog)
            fit(dialog)
            name = save(dialog, f"window-{key}-{theme}")
            if theme == "dark":
                data["windows"][key] = {"name": window["name"], "title": dialog.windowTitle(), "img": {},
                                        "size": [dialog.width(), dialog.height()], "spots": spots(dialog)}
            data["windows"][key]["img"][theme] = name
            dialog.close()
        for i, size in enumerate(PLAN["sizes"]):
            main = main_window(theme, size["size"], size.get("text", 1))
            show_view(main, 5, PLAN["pages"][5]["views"][0])
            name = save(main, f"size-{size['key']}-{theme}")
            if theme == "dark":
                data["sizes"].append({"name": size["name"], "size": [main.width(), main.height()], "img": {},
                                      "spots": spots(main)})
            data["sizes"][i]["img"][theme] = name
            main.close()
    for job in jobs:
        job.result()
    data["code"] = json.loads((HERE / "functions.json").read_text())
    page = (HERE / "page_template.html").read_text()
    (HERE / "index.html").write_text(page.replace("/*DATA*/null", json.dumps(data, ensure_ascii=False,
                                                                             separators=(",", ":"))))
    print(len(list(OUT.glob("*.webp"))), "pictures and index.html written")


# ---------------------------------------------------------------- real windows
def show():
    theme = "light" if "--light" in sys.argv else "dark"
    main = main_window(theme)
    open_windows = []

    def go(key):
        if key in WINDOWS:
            dialog = load(WINDOWS[key]["file"])
            restyle(dialog, theme)
            tidy(dialog)
            connect(dialog)
            open_windows.append(dialog)
            dialog.show()
            fit(dialog)
            return
        for n, page in enumerate(PLAN["pages"]):
            if key == "page_" + page["key"]:
                main.findChild(QTabWidget, "pages").setCurrentIndex(n)
                main.raise_()

    def connect(root):
        for part in root.findChildren(QAbstractButton) + root.findChildren(QAction):
            if part.property("opens"):
                signal = part.triggered if isinstance(part, QAction) else part.clicked
                signal.connect(lambda *_, k=part.property("opens"): go(k))
            elif part.objectName().startswith("close"):
                part.clicked.connect(root.close)

    states = main.menuBar().addMenu("Mockup states")
    for n, page in enumerate(PLAN["pages"]):
        menu = states.addMenu(page["name"])
        for view in page["views"]:
            def change(*_, n=n, view=view):
                show_view(main, n, view)
                connect(main.findChild(QTabWidget, "pages").currentWidget())
            menu.addAction(view["name"]).triggered.connect(change)
    connect(main)
    app.exec()


show() if SHOW else draw()
