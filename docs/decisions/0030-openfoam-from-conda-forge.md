# 0030. OpenFOAM v2412 from conda-forge for now

**Status:** proposed on 28 December 2026.

**Problem:** The plan names v2606. It exists ready-made only as a container, which needs Apptainer on each
computer. conda-forge has v2412, with an exact version in `pixi.lock`.

**Options:** v2606 in a container; build v2606 ourselves; v2412 from conda-forge.

**Choice:** v2412 from conda-forge, in an environment of its own. Our program only starts its programs and
shares files with it, so the GPL does not reach our code. A user may link a newer copy.

**Consequences:** One command installs it, in seconds. Our [check](../tool-checks/openfoam.md) got the same
printed values from both versions. We change to a newer version when conda-forge has one. Until the owner
accepts this, v2606 stays the planned version.
