# 0027. Hearing: circuits first, then one frequency at a time in 3D

**Status:** proposed on 28 December 2026.

**Problem:** Sound swings up to thousands of times each second. FEBio, our main tool for tissue, solves in time steps only. No planned
tool has an ear, or joins a watery fluid with viscosity to thin shells one frequency at a time.

**Options:**

1. FEBio in time for everything in 3D.
2. Two tools that take turns, joined by preCICE.
3. Our own equations in FEniCSx, one frequency at a time.
4. A new tool that has this built in: Code_Aster, or Elmer.

**Choice proposed:** First a chain of small published models, which we write ourselves. Then option 3 for the 3D links, with FEBio for
what stands still and as a second answer. Trial T14 decides, on one slice of a real cochlea. Option 4 is tried if T14 fails.

**Reason:** One solve for each frequency replaces hundreds of steps. FEniCSx is already in the plan, works with complex numbers, and
lets us state the fluid and the membrane as one problem. Option 2 is weak here, because the fluid that moves along weighs far more than
the membrane. The [hearing page](../components/hearing.md) shows the counts.

**Cost:** We write and test the shell and the join of fluid and solid ourselves. Large movements and the active cochlea still need steps in
time. Code_Aster and Elmer would each be one more program to install.
