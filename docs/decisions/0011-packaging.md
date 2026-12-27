# 0011. A core plus installable tools

**Status:** accepted on 27 December 2026

**Problem:** How the tools reach the user.

**Options:** One large build; a core plus packages; user installs everything.

**Choice:** A core installer. Other tools are added with `matrix install` or from the GUI, each in its own environment.

**Reason:** Tools need conflicting library versions. Users download only what they need. GPL tools stay separate.

**Cost:** We must build, host, and test packages such as FEBio.
