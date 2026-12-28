"""Runs work in processes of their own, one after the other, so that a crash or a stop of one harms nothing else."""

import json
import multiprocessing
import os
import re
import signal
import threading
import time
from collections.abc import Callable, Iterator
from pathlib import Path

from matrix import _core
from matrix.engine.study import study
from matrix.engine.study.file import Project, check_study
from matrix.errors import MatrixError

LONGEST_STOP_S = 8  # then a run is ended the hard way
AT_ONCE = 64 * 1024  # bytes of solver messages in one piece
PART = {"mesh": (0.0, 0.2), "fibres": (0.2, 0.25), "solve": (0.25, 0.95), "save": (0.95, 1.0)}  # of the whole run


def work(pipe, environment: dict[str, str], function: Callable, arguments: tuple) -> None:
    """The first function of a new process. Sends progress, and then ("answer", value) or ("error", MatrixError)."""
    alone = threading.Lock()  # two threads may tell something at once

    def send(kind: str, value) -> None:
        with alone:
            pipe.send((kind, value))

    def leave(number, frame):
        raise SystemExit(128 + number)  # also ends the mesher or solver

    def end_with_the_engine():
        try:
            pipe.recv()  # nothing is ever sent, so this returns only when the engine is gone
        except (EOFError, OSError):
            os.kill(os.getpid(), signal.SIGTERM)

    signal.signal(signal.SIGTERM, leave)
    threading.Thread(target=end_with_the_engine, daemon=True).start()
    os.environ.update(environment)
    try:
        send("answer", function(send, *arguments))
    except MatrixError as error:
        send("error", (error.code, error.text, error.fix, error.problems))


def check(send, study_file: str, project: Project) -> list:
    return check_study(study_file, project)


def prepare(send, *arguments) -> study.Prepared:
    return study.prepare(*arguments)


def solve(send, prepared: study.Prepared) -> None:
    def tell(step: str, share: float, text: str) -> None:
        start, end = PART[step]
        send("progress", {"step": step, "share": start + max(share, 0.0) * (end - start), "text": text})

    solver = SolverMessages(prepared.folder / "messages.txt", tell)

    def tell_in_order(step: str, share: float, text: str) -> None:
        if step == "save":  # the solver has ended, so its last words come first
            solver.pass_on()
        tell(step, share, text)

    threading.Thread(target=solver.follow, daemon=True).start()
    try:
        study.solve(prepared, tell_in_order)
    finally:
        solver.pass_on()


class SolverMessages:
    """Passes on what the solver writes, and how far it is."""

    def __init__(self, file: Path, tell: study.Tell):
        self.file, self.tell = file, tell
        self.length, self.share = 0, 0.0
        self.alone = threading.Lock()

    def follow(self) -> None:
        while True:
            self.pass_on()
            time.sleep(0.3)

    def pass_on(self) -> None:
        """Everything that is new since the last time."""
        with self.alone:
            if not self.file.is_file():
                return
            with self.file.open("rb") as file:
                file.seek(self.length)
                while piece := file.read(AT_ONCE):
                    self.length += len(piece)
                    # without titles for a terminal
                    text = re.sub("\x1b\\][^\x07]*\x07", "", piece.decode("utf-8", errors="replace"))
                    if times := re.findall(r"converged at time : ([0-9.e+-]+)", text):
                        self.share = float(times[-1])  # FEBio's time runs from 0 to 1
                    if text := text.strip("\n"):
                        self.tell("solve", min(self.share, 1.0), text)


def start_process(environment: dict[str, str], function: Callable, *arguments):
    ours, theirs = multiprocessing.get_context("spawn").Pipe()
    process = multiprocessing.get_context("spawn").Process(target=work, args=(theirs, environment, function, arguments))
    process.start()
    theirs.close()  # so that the end of the process is noticed
    return process, ours


def lost(process) -> MatrixError:
    process.join()
    return MatrixError("E-ENGINE", f"The program that did this work ended by itself, with code {process.exitcode}",
                       "Start it again. If it happens again, look into engine.log")  # fmt: skip


def ask(environment: dict[str, str], function: Callable, *arguments):
    """Waits for a short piece of work, such as a check."""
    process, pipe = start_process(environment, function, *arguments)
    try:
        kind, value = pipe.recv()
    except EOFError:
        raise lost(process) from None
    process.join()
    if kind == "error":
        raise MatrixError(*value)
    return value


class Job:
    """One run. Its state is also in run.json, and what it told in progress.jsonl, both in its folder."""

    def __init__(self, prepared: study.Prepared, environment: dict[str, str]):
        self.prepared, self.environment = prepared, environment
        self.folder, self.name = prepared.folder, prepared.reading.study.name
        self.state, self.error, self.told = "waiting", None, []
        self.changed = threading.Condition()
        self.process = None
        self.asked_to_stop = False
        self.begin = time.monotonic()
        self.save()

    def is_over(self) -> bool:
        return self.state not in ("waiting", "running")

    def save(self) -> None:
        error = self.error and {"code": self.error.code, "text": self.error.text, "fix": self.error.fix}
        record = {"format": 1, "study": self.name, "state": self.state, "engine": os.getpid(), "error": error}
        _core.write_safely(self.folder / "run.json", json.dumps(record, indent=2) + "\n")

    def change(self, state: str, error: MatrixError | None = None) -> None:
        with self.changed:
            self.state, self.error = state, error
            try:
                self.save()
            except MatrixError as full:  # the disk, for example
                self.state, self.error = "failed", self.error or full
            self.changed.notify_all()

    def tell(self, progress: dict) -> None:
        with self.changed:
            self.told.append(progress)
            self.changed.notify_all()
        try:
            with (self.folder / "progress.jsonl").open("a", encoding="utf-8") as file:
                file.write(json.dumps({"time_s": round(time.monotonic() - self.begin, 2)} | progress) + "\n")
        except OSError:
            pass  # a full disk stops the run at a place that matters more

    def run(self) -> None:
        with self.changed:
            if self.asked_to_stop:
                return
            self.process, pipe = start_process(self.environment, solve, self.prepared)
        self.change("running")
        error = None
        while True:
            try:
                kind, value = pipe.recv()
            except EOFError:
                error = lost(self.process)
                break
            if kind != "progress":
                error = MatrixError(*value) if kind == "error" else None
                break
            self.tell(value)
        self.process.join(LONGEST_STOP_S)
        if self.asked_to_stop and error:
            self.change("stopped", MatrixError("E-TOOL", "The run was stopped", "Run it again"))
        else:
            self.change("failed" if error else "ok", error)

    def stop(self) -> None:
        """Returns when all programs of the run have ended."""
        with self.changed:
            if self.is_over():
                return
            self.asked_to_stop = True
            process = self.process
        if process is None:
            self.change("stopped", MatrixError("E-TOOL", "The run was stopped before it began", "Run it again"))
            return
        process.terminate()
        with self.changed:
            if not self.changed.wait_for(self.is_over, LONGEST_STOP_S):
                process.kill()
                self.changed.wait_for(self.is_over)

    def watch(self, goes_on: Callable[[], bool]) -> Iterator[dict]:
        """All that was told, from the beginning, and then what is new, until the run is over. An empty one means
        that nothing happened for a moment, so that a client can leave."""
        shown = 0
        while goes_on():
            with self.changed:
                self.changed.wait_for(lambda: len(self.told) > shown or self.is_over(), timeout=0.25)
                new, over = self.told[shown:], self.is_over()
            if over and not new:
                return
            yield from new or [{}]
            shown += len(new)


class Jobs:
    """All runs of this engine. They wait for each other."""

    def __init__(self, at_once: int = 1):
        self.known: dict[str, Job] = {}
        self.free = threading.Semaphore(at_once)

    def start(self, prepared: study.Prepared, environment: dict[str, str]) -> Job:
        job = self.known[str(prepared.folder)] = Job(prepared, environment)
        if any(not other.is_over() for other in list(self.known.values()) if other is not job):
            job.tell({"step": "wait", "share": 0.0, "text": "Waiting for another run to end"})
        threading.Thread(target=self.take_turn, args=(job,), daemon=True).start()
        return job

    def take_turn(self, job: Job) -> None:
        with self.free:
            job.run()

    def busy(self) -> bool:
        return any(not job.is_over() for job in list(self.known.values()))

    def end(self) -> None:
        for job in list(self.known.values()):
            job.stop()
