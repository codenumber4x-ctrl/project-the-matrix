"""What the window, the command line, and Python may ask of the engine, over gRPC on the same computer.

Started as `python -m matrix.engine.service SOCKET`. Its messages go to engine.log beside the socket.
"""

import fcntl
import os
import signal
import sys
import threading
import time
from collections.abc import Iterator
from concurrent import futures
from contextlib import contextmanager
from pathlib import Path

import grpc

from matrix.engine import jobs
from matrix.engine.study.file import Project
from matrix.errors import MatrixError, Problem
from matrix.wire import engine_pb2 as wire
from matrix.wire import engine_pb2_grpc as wire_grpc

IDLE_S = float(os.environ.get("MATRIX_ENGINE_IDLE_S") or 600)  # without a run or a question it ends
AT_ONCE = int(os.environ.get("MATRIX_ENGINE_RUNS") or 1)
CALLS = 64  # at the same time. Each watched run takes one


def as_wire(problem: Problem | MatrixError) -> wire.Problem:
    if isinstance(problem, MatrixError):
        return wire.Problem(code=problem.code, text=problem.text, fix=problem.fix, level="stop")
    return wire.Problem(code=problem.code, text=problem.text, fix=problem.fix, line=problem.line or 0,
                        field=problem.field, level=problem.level)  # fmt: skip


def info(job: jobs.Job) -> wire.RunInfo:
    return wire.RunInfo(folder=str(job.folder), study=job.name, state=job.state, error=job.error and as_wire(job.error))


def environment_of(asked: wire.StudyRequest) -> dict[str, str]:
    return {"MATRIX_TOOLS": asked.tools, "MATRIX_ANATOMY": asked.anatomy}


def project_of(asked: wire.StudyRequest) -> Project:
    return Project(Path(asked.project) if asked.project else None, asked.items or "[]")


class Service(wire_grpc.EngineServicer):
    def __init__(self):
        self.jobs = jobs.Jobs(AT_ONCE)
        self.open_calls = 0
        self.last_call = time.monotonic()
        self.counting = threading.Lock()

    @contextmanager
    def client(self) -> Iterator[None]:
        with self.counting:
            self.open_calls += 1
        try:
            yield
        finally:
            with self.counting:
                self.open_calls -= 1
                self.last_call = time.monotonic()

    def is_idle(self) -> bool:
        return not self.open_calls and not self.jobs.busy() and time.monotonic() - self.last_call > IDLE_S

    def CheckStudy(self, asked, context):
        with self.client():
            try:
                found = jobs.ask(environment_of(asked), jobs.check, asked.study, project_of(asked))
            except MatrixError as error:
                return wire.CheckAnswer(error=as_wire(error))
            return wire.CheckAnswer(problems=map(as_wire, found))

    def StartRun(self, asked, context):
        with self.client():
            environment = environment_of(asked)
            try:
                prepared = jobs.ask(environment, jobs.prepare, asked.study, asked.folder, asked.cores or None,
                                    asked.mesh or None, asked.allow_holes, project_of(asked))  # fmt: skip
                return wire.RunAnswer(run=info(self.jobs.start(prepared, environment)))
            except MatrixError as error:
                return wire.RunAnswer(error=as_wire(error), mistakes=map(as_wire, error.problems))

    def WatchRun(self, asked, context):
        with self.client():
            job = self.job(asked, context)
            for told in job.watch(context.is_active):
                yield wire.Progress(**told)
            yield wire.Progress(end=info(job))

    def StopRun(self, asked, context):
        with self.client():
            job = self.job(asked, context)
            job.stop()
            return wire.RunAnswer(run=info(job))

    def ListRuns(self, asked, context):
        with self.client():
            return wire.RunList(runs=map(info, list(self.jobs.known.values())))

    def job(self, asked: wire.RunRequest, context) -> jobs.Job:
        if (job := self.jobs.known.get(asked.folder)) is None:
            context.abort(grpc.StatusCode.NOT_FOUND, "This engine does not know the run")
        return job


def serve(address: Path) -> None:
    """Listens on a socket that only this user can open. Ends when it was idle for long, or when asked to."""
    os.umask(0o077)
    lock = address.with_suffix(".lock").open("w")
    try:
        fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
    except BlockingIOError:
        return  # another one was faster
    address.unlink(missing_ok=True)  # of an engine that crashed

    asked_to_end = threading.Event()
    for number in (signal.SIGTERM, signal.SIGINT):
        signal.signal(number, lambda *_: asked_to_end.set())
    service = Service()
    server = grpc.server(futures.ThreadPoolExecutor(CALLS), options=[("grpc.max_receive_message_length", 64 << 20)])
    wire_grpc.add_EngineServicer_to_server(service, server)
    server.add_insecure_port(f"unix:{address}")
    server.start()
    while not asked_to_end.wait(0.5) and not service.is_idle():
        pass
    server.stop(grace=1).wait()
    service.jobs.end()
    address.unlink(missing_ok=True)


if __name__ == "__main__":
    serve(Path(sys.argv[1]))
