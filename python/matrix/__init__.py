"""The Matrix in Python: import matrix as mx."""

from matrix import results
from matrix._core import __version__
from matrix.commands import Q, UserSettings, doctor, looks, show
from matrix.errors import MatrixError, Problem
from matrix.files import check, convert, mesh, repair
from matrix.project import Material, Project, current, new, open
from matrix.results import open_run
from matrix.study import run
from matrix.tools import Tools

settings = UserSettings()  # mx.settings["saving.mode"]
tools = Tools()  # mx.tools.febio.describe("neo-Hookean")

__all__ = ["Material", "MatrixError", "Problem", "Project", "Q", "Tools", "UserSettings", "__version__", "check", "convert",
           "current", "doctor", "looks", "mesh", "new", "open", "open_run", "repair", "results", "run", "settings", "show",
           "tools"]  # fmt: skip
