# 0010. C++20 and Python 3.13

**Status:** accepted on 27 December 2026. Since [0027](0027-program-in-cpp.md), devices are C++ too.

**Problem:** Which languages we use.

**Options:** C++ and Python; Rust; Python only.

**Choice:** C++20 for the window, core, and heavy work. Python 3.13 for scripts, plugins, devices, and fitting.

**Reason:** Every main tool has a C++ or Python interface. Versions follow the VFX Reference Platform, except Qt. DOLFINx and Kratos already need C++20, and a test window with Qt, ParaView, and Open CASCADE built and ran as C++20. See [languages and compatibility](../build/language-and-compatibility.md).

**Cost:** Two languages to build and test.
