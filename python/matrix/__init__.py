"""The Matrix in Python: import matrix as mx."""

from matrix._core import __version__
from matrix.errors import MatrixError, Problem
from matrix.files import check, mesh
from matrix.study import run

__all__ = ["MatrixError", "Problem", "__version__", "check", "mesh", "run"]
