# 0005. Reuse mature tools through adapters

**Status:** accepted

**Problem:** Write solvers or reuse them.

**Options:** Write our own; reuse; mix.

**Choice:** Reuse, each behind an adapter. Write our own only where a test shows a tool falls short.

**Reason:** Proven solvers take years to build. An adapter lets us swap one later.

**Cost:** We depend on other projects' releases and must build and test each.
