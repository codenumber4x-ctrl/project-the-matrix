"""The Matrix in Python: import matrix as mx."""

from matrix._core import __version__
from matrix.errors import MatrixError, Problem
from matrix.files import check, convert, mesh, repair
from matrix.results import open_run
from matrix.study import run
from matrix.tools import Tools

tools = Tools()  # mx.tools.febio.describe("neo-Hookean")

__all__ = ["MatrixError", "Problem", "Tools", "__version__", "check", "convert", "mesh", "open_run", "repair", "run", "tools"]
