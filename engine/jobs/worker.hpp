#pragma once

namespace matrix::engine {

/// The whole life of a worker, see WorkerProcess: reads one order from the standard input, does it, and tells
/// about it on the standard output. It ends, with the mesher or solver it started, when it is asked to or
/// when the engine is gone. Gives the exit code.
int work();

}  // namespace matrix::engine
