# 0024. Study files, checks, and results of the first version

**Status:** accepted on 27 December 2026, with choice B. The C++ of the plan stays the goal, so the plan pages
stay as they are.

**Later:** 1, 2, and 5 are in C++ since 28 December 2026, with the engine of [0027](0027-program-in-cpp.md).

**Problem:** The first version that runs from a study to a result differs from the plan in five places.

| | The plan says | Now |
|---|---|---|
| 1. Reading and checking a study | C++: `files/yaml.cpp`, `validation/validate.cpp`, `validation/schema.cpp` | Python: `engine/study/read.py` |
| 2. Origin of results, balance of forces | C++: `results/origin.cpp`, `results/balance.cpp` | Python: `engine/study/study.py` |
| 3. Study file | Physics, regions, and order of steps. Parts, materials, and conditions stand in the project | One file with part, mesh, regions, material, fibres, conditions, and settings. One step only. The sample study in [projects and files](../architecture/data-and-files.md) is refused |
| 4. Results | HDF5 in the VTKHDF layout | `result.vtu` for ParaView, and `summary.json` |
| 5. Checks of a file | One schema makes checks, forms, and the reference page | Written by hand, each with line and field. No schema |

**Options:**

- **A.** Move 1 and 2 to C++, as planned, before more is built on them.
- **B.** Keep them in Python until projects exist, then write them in C++ with the schema.
- **C.** Keep them in Python for good, and change the plan.

**Choice:** B for 1, 2, and 5. For 3 and 4, accept them as first steps: a project file and
VTKHDF replace them when their issues are done. Meshing, solving, reading, and writing of large data
are in C++ already.

**Reason:** It lets a user run a study now. The owner's rule that C++ is the program and Python the
scripting language is met once projects exist.

**Cost:** With B, about 700 lines of Python are written again later, and study files of this first
format must be converted.
