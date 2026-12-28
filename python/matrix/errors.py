"""One kind of exception for everything a user can put right."""

from dataclasses import dataclass

# The same numbers as in docs/modules/errors.md. A test compares them.
EXIT_CODES = {
    "E-VERSION": 5, "E-CONFIG": 3, "E-INPUT": 2, "E-UNIT": 2, "E-NOTFOUND": 2, "E-DISK": 1,
    "E-READ": 1, "E-SHAPE": 3, "E-MESH": 3, "E-EXPORT": 2, "E-CHECK": 3, "E-MISSING": 5,
<<<<<<< HEAD
    "E-TOOL": 4, "E-CONVERGE": 4, "E-RESULT": 1,
    "E-FORMAT": 1, "E-LOCKED": 1, "E-DECLINED": 2, "E-MEMORY": 3,
=======
    "E-TOOL": 4, "E-CONVERGE": 4, "E-RESULT": 1, "E-ENGINE": 1,
>>>>>>> worktree-wf_c678e04c-b70-2
}  # fmt: skip


@dataclass(frozen=True)
class Problem:
    """Something to put right, or to know about."""

    code: str
    text: str
    fix: str
    line: int | None = None  # in a settings file, from 1
    field: str = ""  # such as mesh.size
    level: str = "stop"  # or warn

    def __str__(self) -> str:
        place = f"line {self.line}, {self.field}: " if self.line else ""
        return f"{place}{self.text}. {self.fix}"


class MatrixError(Exception):
    """Has a code, what is wrong (text), and what to do next (fix)."""

    def __init__(self, code: str, text: str, fix: str, problems: tuple[Problem, ...] = ()):
        super().__init__(code, text, fix)
        self.code, self.text, self.fix, self.problems = code, text, fix, tuple(problems)

    @property
    def exit_code(self) -> int:
        """What a command ends with. 1 stands for an unexpected fault."""
        return EXIT_CODES.get(self.code, 1)

    def __str__(self) -> str:
        return "\n  ".join([f"{self.code}: {self.text}. {self.fix}", *map(str, self.problems)])
