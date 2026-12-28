# 0029. Every part works first, realism comes later

**Status:** accepted on 28 December 2026.

**Problem:** Work went deep into single simulations, such as hearing, while other parts of the platform had
no code.

**Options:** One physics in depth at a time; every part of the platform working from end to end first.

**Choice:** Every part first. A simulation is a test of the platform for now, not a result to believe. No
values are tuned to match people or measurements.

A part counts as working when all of this has been seen to work, in the window, on the command line, and in
Python:

1. Its files are imported, and a mesh is made where it needs one.
2. Faces, sides, and volumes can be selected and named.
3. Every model, boundary condition, constraint, and setting of the tool can be chosen and filled in.
4. The run starts, shows progress, and stops when asked.
5. Results are saved at the stated intervals, in a clean folder with settings and versions.
6. The results open in the results view, with every ParaView filter.
7. Another tool for the same job can take its place without a change of the project.

The order: FEBio with all that FEBio Studio offers; flow and heat; meshers that can be swapped; light and
rendering; sound; ordinary and partial differential equations of the user; moving bodies; then the rest of
the plan. Tools are bound in as they are, and their code is never changed.

**Reason:** Owner's decision.

**Cost:** Comparison with measurements waits. Results carry the warning that they were not compared. The
work on [hearing](0026-inner-ear-as-a-test-case.md) waits, and stays saved.
