# 0027. The program is C++, and Python is for scripting

**Status:** accepted on 28 December 2026. Replaces the part of [0010](0010-languages.md) that gave devices to
Python.

**Problem:** The plan disagreed with itself. One page gave the engine to C++, another to "Python, C++
where slow". The job queue, the service, and the steps of a run were written in Python.

**Options:** Leave each part free; everything in C++; C++ for the program, Python for scripting.

**Choice:** C++ for the program, Python for scripting, with few exceptions.

| C++ | Python |
|---|---|
| Window, core, geometry, engine, adapters, results, tool manager | Command line, `import matrix`, the user's own scripts and rules |
| Whatever runs inside the steps of a simulation, such as muscles, sensors, and nerves | Fitting to measurements and reports |
| | Scripts that run inside another tool, such as Blender or ParaView |

Python may stay in a small part of the program where the difference does not matter. The page of that part
then says so, with the reason.

**Reason:** Owner's decision. The program starts and runs without waiting for Python, and one language
holds its rules.

**Cost:** The engine is rewritten. First trials of new physics may still be written in Python, and move to
C++ before a study uses them.
