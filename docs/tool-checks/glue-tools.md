# Glue tools: nanobind, gRPC, Pydantic, Typer

**Result:** works

## Tested

| Item | Value |
|---|---|
| nanobind | 3.1.0, compiled with GCC 14.4.0 from conda-forge as C++20 |
| gRPC | grpcio and grpcio-tools 1.86.1, with protobuf 7.37.1 |
| Pydantic | 2.14.4 |
| Typer | 0.30.1 |
| Used with | Python 3.13.18, NumPy 2.5.5, pytest 9.2.0 |
| Source | PyPI, ready-built packages; compiler, CMake and Ninja from conda-forge |
| Install size | 115 MB for the Python environment, 389 MB for the compiler environment |
| Install time | 4 s and 10 s, downloads partly cached |
| Date | 27 December 2026 |

## How to repeat

```bash
micromamba create -n glue -c conda-forge python=3.13 gxx_linux-64=14 cmake ninja pip
micromamba activate glue
pip install nanobind==3.1.0 grpcio==1.86.1 grpcio-tools==1.86.1 pydantic==2.14.4 typer==0.30.1 numpy pytest
IN=inputs/glue-tools; mkdir gen
cmake -S $IN/nb -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER=$CXX -DPython_EXECUTABLE=$(which python)
cmake --build build -j1
python -m grpc_tools.protoc -I $IN --python_out=gen --grpc_python_out=gen $IN/job.proto
PYTHONPATH=build:gen python -m pytest -v $IN/test_glue.py
```

## Results

23 of 23 tests passed in 6 s. Building the nanobind module took 20 s.

| Check | Expected | Got | Error | Run time | Pass |
|---|---|---|---|---|---|
| nanobind: NumPy array of a million numbers into C++ | same memory address, change seen in Python | same | 0 | 6 s for all tests | yes |
| nanobind: C++ memory to NumPy | no copy, stays alive while any view is used | same | 0 | same | yes |
| nanobind: wrong number type, gaps, or wrong shape | refused, 4 cases | `TypeError` in all 4 | | same | yes |
| nanobind: C++ error | becomes a Python error with its text | `ValueError` | | same | yes |
| gRPC over a Unix socket file: progress | 20 messages in order | 20 in order | 0 | same | yes |
| gRPC: client cancels at step 5 of 100,000 | server stops before step 50 | server stopped and counted one cancel | | same | yes |
| Pydantic: `250 ms`, `0.3 MPa` | 0.25 s, 300,000 Pa | same | rounding only | same | yes |
| Pydantic: 5 bad settings | one clear message naming the setting | same in all 5 | | same | yes |
| Pydantic: JSON Schema | required names, limits, allowed units | present | | same | yes |
| Typer: exit codes, inside the test and as a real process | 0, 2, 2, 4, 0, 2 | same | 0 | same | yes |
| Typer and Pydantic: settings file with a wrong unit | exit code 3 and message | same | | same | yes |

The message for a wrong unit reads: `duration: Value error, 'kPa' is not a unit of time; use one of: s, ms`.

## Trouble and fixes

| What happened | Cause | Fix |
|---|---|---|
| None in these tests | | |

## What this means for the plan

- All four work together under Python 3.13 with NumPy 2.5.
- **nanobind:** mark array inputs `.noconvert()`. Then a wrong type is an error; without it
  nanobind may convert by making a copy (from its documentation, not tested).
- **gRPC:** a cancel does not stop the server's work by itself. The engine must check a stop
  flag between steps. Unix sockets were tested on Linux only.
- **Pydantic:** has no units of its own. Ours is about 20 lines for two kinds of unit; for the
  full platform compare this with a units library.
- **Typer:** uses exit code 2 for wrong use. Keep 0 and 2 as they are and give our own errors
  other numbers (here 3 for refused settings, 4 for a failed run).
- The gRPC test was Python to Python. A C++ or Qt client was not tested.
