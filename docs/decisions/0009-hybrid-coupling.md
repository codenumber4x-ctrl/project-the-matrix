# 0009. Hybrid coupling

**Status:** accepted on 27 December 2026

**Problem:** How different physics exchange results.

**Options:** Separate solvers; one combined solver; both.

**Choice:** Combined inside one solver where the link is strong. Separate solvers joined by preCICE elsewhere.

**Reason:** Keeps physics independent and replaceable, and stable where it matters.

**Cost:** Separate solvers can become unstable together. No FEBio adapter for preCICE was found, so we expect to write one.
