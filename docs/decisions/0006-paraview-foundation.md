# 0006. Build the desktop application on ParaView

**Status:** proposed

**Problem:** How to show results and 3D scenes.

**Options:** Plain VTK; ParaView libraries; our own viewer.

**Choice:** ParaView libraries inside our own window.

**Reason:** Gives all readers, filters, plots, remote rendering, and scripting. BSD licence. Designed for building other applications.

**Cost:** The main window must be C++. We follow its Qt and VTK versions. Trial T1 must confirm it.
