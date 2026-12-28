# Languages, compiler, and compatibility

## Languages

| Part | Language | Why |
|---|---|---|
| Window, core, geometry, engine, adapters, devices, results, tool manager | **C++20**, GNU extensions off | ParaView, Qt, FEBio, and Open CASCADE are C++. DOLFINx and Kratos already need C++20 |
| Scripts, fitting, command line, and scripts inside other tools | **Python 3.13** | Every main tool has a Python interface for it. See [decision 0027](../decisions/0027-program-in-cpp.md) |
| Build files | CMake | Used by nearly every tool here |
| Data files | YAML for settings, JSON Schema for checks | Readable, takes comments, and safe to open. See [decision 0012](../decisions/0012-project-files.md) |

**Not C++23:** support is not complete in every compiler and tool we must build with.
**Not C++17:** DOLFINx headers would not compile.

### Rules for our C++

- Use: concepts, `std::span`, `std::format`, designated initialisers, `std::jthread`.
- Do not use yet: modules and coroutines. Build tools and debuggers handle them unevenly.
- No raw `new` or `delete`. Errors that a user can cause return a value, not an exception.
- Physical values carry their unit in the type or in the name at every interface.
- No C++ types from a solver appear outside its adapter.
- Warnings stop the build: `-Wall -Wextra -Wpedantic -Wconversion -Werror`.

## Compiler and build tools

| Job | Tool | Version | Status |
|---|---|---|---|
| Main compiler | GCC, from conda-forge | 14.4.0 | In use |
| Second compiler, finds other mistakes | Clang | 23.1 | Tool installed, build not tested |
| Lowest system library | glibc | 2.34 | Tested: our sample program needs exactly 2.34 |
| Describes the build | CMake | 4.5.1 | In use |
| Describes the build of FEBio and fTetWild only | CMake | 3.29.6 | In use. Their build files do not work with 4.5 |
| Runs the build | Ninja | 1.13.2 | In use |
| Skips repeated work | ccache | 4.14.4 | In use |
| Style | clang-format | 23.1 | In use |
| Mistakes | clang-tidy | 23.1 | Not in the build yet |
| Memory and undefined behaviour | Sanitizers in GCC | 14.4.0 | Tested |
| C++ tests | Catch2 | 3.16.1 | In use |
| Joins C++ and Python | nanobind | 3.1.0 | See [tool checks](../tool-checks/index.md) |
| GPU code, optional | CUDA compiler | Set with the cluster in T10 | Not tested |
| Installs the tools in use | Pixi | 0.87.0 | In use |

The compiler comes from conda-forge rather than from Ubuntu, so everyone has the same one,
and it matches the libraries we link with.

### How the compiler will be used

```mermaid
flowchart LR
  P["pixi install<br/>gets compiler and libraries"] --> C["cmake --preset release<br/>finds Qt, ParaView, OCCT"]
  C --> N["ninja<br/>decides what changed"]
  N --> CC["ccache<br/>seen before?"]
  CC -- no --> G["g++ -std=c++20<br/>.cpp to .o"]
  CC -- yes --> O["stored .o"]
  G --> L["linker<br/>libraries and programs"]
  O --> L
  L --> T["ctest<br/>unit and contract tests"]
  T --> K["package<br/>core and tool packs"]
```

| Preset | Flags | Used for |
|---|---|---|
| `debug` | `-O0 -g` | Finding faults step by step |
| `release` | `-O2 -g -DNDEBUG` | Daily work and packages |
| `sanitize` | `-O1 -g -fsanitize=address,undefined` | Every pull request |
| `threads`, planned | `-O1 -g -fsanitize=thread` | Nightly |
| `coverage`, planned | `--coverage` | Weekly |
| `clang`, planned | Clang, same flags as release | Nightly |

We do not use `-march=native` or `-ffast-math` in packages. The first can fail on another
computer, and the second can change results.

### Build scripts

Each is one Pixi task from `pixi.toml`, the same on a laptop and in automatic checks.

| Command | What it runs | State |
|---|---|---|
| `pixi run configure` | `cmake --preset release` | Set up |
| `pixi run build` | Configure, then `cmake --build --preset release` | Set up |
| `pixi run test` | Build, then `ctest --preset release` | Set up |
| `pixi run matrix` | The program itself, as `python -m matrix`, after a build | Set up |
| `pixi run test-sanitize` | The same with the `sanitize` preset | Set up |
| `pixi run format` | clang-format changes our C++ files | Set up |
| `pixi run check` | clang-format, changes nothing. Later also clang-tidy, licences, secrets | Partly |
| `pixi run -e tools ftetwild` | Builds fTetWild from its fixed commit into `.tools/ftetwild/` | Set up |
| `pixi run -e tools febio` | Builds FEBio from its fixed commit into `.tools/febio/` | Set up |
| `pixi run docs` | Sphinx, with warnings as errors | Planned |
| `pixi run mockup` | `design/gui/build_mockup.py` | Planned |
| `pixi run package` | Makes the installer packs | Planned |

### Order of building

1. Core library, with no Qt and no solver. It builds in seconds and is tested alone.
2. Geometry and mesh workers.
3. Engine and adapters. FEBio 4.13 is built once and kept as a package.
4. Python module.
5. Desktop window, which is last because it links the most.

### What we learned by trying it

A throwaway program was compiled with this exact set. It opened a Qt window, started
ParaView's application core, made a sphere through it, and made a CAD box. All its tests
passed, also with memory checks on.

| Trouble | Fix to carry into the real build |
|---|---|
| CMake stopped: `LibXml2::LibXml2` not found | Add `libxml2-devel`; the ParaView package does not bring it |
| Window stopped: `undefined symbol: PyTuple_SetItem` | Link `Python3::Python` with `-Wl,--no-as-needed` |
| ParaView failed to draw without a screen | Use a virtual screen (Xvfb) in automatic checks |
| FEBio build is long: about 17 minutes of processor time | Build once, store as a package |
| GCC 14 stops on FEBio: `std::find_if` is used without `<algorithm>` | Compiler option `-include algorithm`. FEBio's source stays [unchanged](../decisions/0022-dependencies-unchanged.md) |
| FEBio and fTetWild do not configure with CMake 4.5 | Build only these two with CMake 3.29 |

## What each tool requires

Read from each tool's own build files at the exact release.

| Tool | C++ | Lowest compiler | Lowest CMake | Notes |
|---|---|---|---|---|
| FEBio 4.13 | 17 | Not stated | 3.10 | Works without MKL, using a slower solver. It also builds as C++20 with GCC 13.3. Without MKL, both need `-DCMAKE_EXE_LINKER_FLAGS=-fopenmp` |
| ParaView 6.2.1 | 17, through VTK | GCC 8, Clang 5 | 3.12 | With Qt 6 it needs 6.9 or newer |
| VTK 9.7 | 17 | GCC 8, Clang 7 | 3.12 | |
| Open CASCADE 8.0.2 | 17, allows 20 | Not stated | 3.10 | |
| OpenUSD 26.11 | 17 | Tested with GCC 11.5 | 3.27 | |
| Netgen 6.2.2604 | 17 | Not stated | 3.16 | Its own window can be left out |
| Manifold 4.0.0 | 17 | Not stated | 3.18 | |
| fTetWild | 14 | Not stated | 3.20 | Needs GMP |
| Project Chrono 10.0.0 | 17, or 14 | GCC 7.1 | 3.18 | Eigen 3.3 or 5.0 |
| Kratos 10.4.4 | 20 in its build file | GCC 10, Clang 12 | 3.15 | Its guide still says 17 and CMake 3.20 |
| DOLFINx 0.11, 0.12 | **20** | Not stated | 3.21, 3.26 | MPI 3 needed. 0.12 needs Boost 1.81 |
| MFEM 4.10 | 17; 20 with RAJA | Not stated | 3.12 | |
| preCICE 3.5.0 | 17 | GCC 7, Clang 14 | 3.28.3 | PETSc 3.19, Boost 1.83 |
| SUNDIALS 7.9.0 | C library | Not stated | 3.18 | |
| HDF5 2.3.1 | C library | Not stated | 3.26 | |
| Mitsuba 3.10.0 | 17 | Not stated | 3.13 | Python 3.10; NVIDIA driver 535 for GPU |
| nanobind 3.1.0 | Not read | Not stated | 3.15 | Python 3.10 |
| gRPC 1.86.1 | 17 | Not stated | 3.22 | |
| Catch2 3.16.1 | Not read | Not stated | 3.16 | |
| MOOSE | Not found | Not found | Not found | Its site refuses automatic reading |

Solvers run as separate programs, so a C++17 solver and our C++20 core do not need to match.

## Do the versions fit together?

conda-forge was asked for each set, with Python 3.13 and glibc 2.34. All sets had an answer.
This proves the versions can be installed together, not that they work together. The
[tool checks](../tool-checks/index.md) cover that.

| Environment | Main versions chosen | MPI |
|---|---|---|
| Core | ParaView 6.2.1, Qt 6.12.1, Open CASCADE 8.0.2, OpenUSD 26.08, HDF5 2.3.1, SUNDIALS 7.9.0, Netgen 6.2.2602 | MPICH 5.0.3 |
| Equations and coupling | DOLFINx 0.11.0, PETSc 3.25.6, preCICE 3.4.0, HDF5 1.14.6 | OpenMPI 5.0.11 |
| Whole body | Project Chrono 10.0.0 | None |
| Large PDEs | MFEM 4.8 | MPICH 4.3.2 |
| Air | OpenFOAM 2412, PETSc 3.23.5 | MPICH 4.3.2 |

**Conflicts found, and what we do**

| Conflict | Decision |
|---|---|
| Forcing all tools into one environment lowers HDF5 from 2.3.1 to 1.14.6 | One environment per tool group |
| The groups use different MPI kinds | Solvers never share an MPI job. preCICE joins them over sockets |
| VFX Platform 2027 lists Qt 6.8, but ParaView 6.2 needs 6.9 | Qt 6.12.1, the one ParaView is packaged with |
| preCICE 3.5.0 and PETSc 3.26 do not install with DOLFINx 0.11 | Use preCICE 3.4.0 and PETSc 3.25.6 until conda-forge catches up |
| conda-forge has OpenFOAM 2412 and MFEM 4.8, not the newest | Start with those. Build v2606 and 4.10 only if a feature is needed |
