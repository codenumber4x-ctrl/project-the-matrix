"""Small line charts as SVG files, which any browser opens. Colours tell apart up to six lines, each also named."""

from dataclasses import dataclass, field
from html import escape
from pathlib import Path

import numpy as np

COLOURS = ["#257de0", "#f47230", "#00b894", "#f2a600", "#ee7fac", "#008a17"]
INK, QUIET, GRID, PAPER = "#191919", "#666666", "#e4e4e4", "#ffffff"
WIDTH, HEIGHT, LEFT, RIGHT, TOP, BOTTOM = 620, 380, 66, 118, 78, 52


@dataclass
class Chart:
    title: str
    under_title: str
    x_name: str
    y_name: str
    x_ticks: list
    y_ticks: list
    x_log: bool = False
    marks: list = field(default_factory=list)  # each is a function of the two scales

    def place(self, x, y) -> tuple[np.ndarray, np.ndarray]:
        turn = np.log10 if self.x_log else np.asarray
        low, high = turn(self.x_ticks[0]), turn(self.x_ticks[-1])
        across = (turn(np.asarray(x, float)) - low) / (high - low)
        up = (np.asarray(y, float) - self.y_ticks[0]) / (self.y_ticks[-1] - self.y_ticks[0])
        return LEFT + across * (WIDTH - LEFT - RIGHT), HEIGHT - BOTTOM - up * (HEIGHT - TOP - BOTTOM)

    def line(self, x, y, number: int, name: str = "", name_at: int = -1):
        """`name_at` is the point beside which the name stands."""
        px, py = self.place(x, y)
        path = " ".join(f"{a:.1f},{b:.1f}" for a, b in zip(px, py, strict=True))
        self.marks.append(f'<polyline points="{path}" fill="none" stroke="{COLOURS[number]}" stroke-width="2" '
                          f'stroke-linejoin="round"><title>{escape(name)}</title></polyline>')  # fmt: skip
        if name:
            self.label(px[name_at] + 7, py[name_at] + 4, name)

    def label(self, px: float, py: float, text: str):
        self.marks.append(f'<text x="{px:.1f}" y="{py:.1f}" fill="{INK}">{escape(text)}</text>')

    def points(self, x, y, number: int, names: list[str]):
        for a, b, name in zip(*self.place(x, y), names, strict=True):
            self.marks.append(f'<circle cx="{a:.1f}" cy="{b:.1f}" r="4.5" fill="{COLOURS[number]}" stroke="{PAPER}" '
                              f'stroke-width="2"><title>{escape(name)}</title></circle>')  # fmt: skip

    def dots(self, x, y, number: int):
        path = "".join(f"M{a:.1f} {b:.1f}h1.6" for a, b in zip(*self.place(x, y), strict=True))
        self.marks.append(f'<path d="{path}" stroke="{COLOURS[number]}" stroke-width="1.6"/>')

    def band(self, x, low, high):
        ax, ay = self.place(x, low)
        bx, by = self.place(x, high)
        corners = [*zip(ax, ay, strict=True), *reversed([*zip(bx, by, strict=True)])]
        path = " ".join(f"{a:.1f},{b:.1f}" for a, b in corners)
        self.marks.insert(0, f'<polygon points="{path}" fill="{QUIET}" opacity="0.14"/>')

    def key(self, *entries: tuple[str, str]):
        """What each kind of mark stands for, above the plot: kind is a number of a colour, or "band"."""
        x = LEFT
        for kind, text in entries:
            fill = f'fill="{QUIET}" opacity="0.3"' if kind == "band" else f'fill="{COLOURS[int(kind)]}"'
            self.marks.append(f'<rect x="{x}" y="{TOP - 22}" width="11" height="11" rx="2" {fill}/>')
            self.label(x + 16, TOP - 12, text)
            x += 30 + 6.3 * len(text)

    def svg(self) -> str:
        frame = []
        for tick in self.y_ticks:
            _, y = self.place(self.x_ticks[0], tick)
            frame.append(f'<path d="M{LEFT} {y:.1f}H{WIDTH - RIGHT}" stroke="{GRID}"/>')
            frame.append(f'<text x="{LEFT - 7}" y="{y + 4:.1f}" fill="{QUIET}" text-anchor="end">{tick:g}</text>')
        for tick in self.x_ticks:
            x, _ = self.place(tick, self.y_ticks[0])
            frame.append(
                f'<text x="{x:.1f}" y="{HEIGHT - BOTTOM + 18}" fill="{QUIET}" text-anchor="middle">{tick:g}</text>'
            )
        middle = (TOP + HEIGHT - BOTTOM) / 2
        frame += [
            f'<text x="16" y="24" fill="{INK}" font-size="15" font-weight="600">{escape(self.title)}</text>',
            f'<text x="16" y="42" fill="{QUIET}">{escape(self.under_title)}</text>',
            f'<text x="{(LEFT + WIDTH - RIGHT) / 2}" y="{HEIGHT - 12}" fill="{QUIET}" text-anchor="middle">{escape(self.x_name)}</text>',
            f'<text transform="translate(16 {middle}) rotate(-90)" fill="{QUIET}" text-anchor="middle">{escape(self.y_name)}</text>',
        ]
        return "\n".join(frame + self.marks)


def save(path: Path, *charts: Chart):
    """One or more charts, two beside each other."""
    columns = min(len(charts), 2)
    rows = -(-len(charts) // columns)
    parts = [
        f'<g transform="translate({n % columns * WIDTH} {n // columns * HEIGHT})">{chart.svg()}</g>'
        for n, chart in enumerate(charts)
    ]
    size = f'width="{columns * WIDTH}" height="{rows * HEIGHT}"'
    head = f'<svg xmlns="http://www.w3.org/2000/svg" {size} font-family="sans-serif" font-size="12">'
    path.write_text("\n".join([head, f'<rect width="100%" height="100%" fill="{PAPER}"/>', *parts, "</svg>"]), "utf-8")
