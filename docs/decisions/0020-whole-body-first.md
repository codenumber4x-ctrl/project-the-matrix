# 0020. Start with the whole Z-Anatomy body

**Status:** accepted on 27 December 2026

**Problem:** What the platform is first built and tried on.

**Options:** One muscle, as in [decision 0019](0019-gracilis-first.md); one arm; the whole body.

**Choice:** The whole body. In the owner's words, in short: start with Z-Anatomy, use the meshing
tools on it, add each solver step by step, and use Z-Anatomy itself or the original it came from.
Never our own 3D shapes.

**Reason:** Owner's decision.

**What follows:**

- One path for all parts: file, mesh, solve, compare. Nothing is made for one part only.
- The approved muscle tests and their limits stay.
- Approved tests that named a block, beam, ball, or straight muscle use real bones and muscles
  instead. The owner agreed on 27 December 2026. An exact answer is still possible: a known movement
  is given to the whole surface, and the inside must follow it exactly.
- Which muscle's measurements judge the muscle model is still open. The published measurements we
  have are for the [gracilis](../references/muscle-data.md), and that page stays as a reference.

| Step | Work |
|---|---|
| 1 | Any part, from file to mesh to FEBio |
| 2 | The whole body loaded and meshed |
| 3 | Muscles move bones, with Project Chrono |
| 4 | Heat, touch, and surroundings |

**Cost:** A detailed solid model of the whole body at once needs a cluster. A laptop does all parts
one by one, or the whole body simplified with one region in detail.
