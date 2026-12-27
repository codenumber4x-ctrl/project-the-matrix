# 0022. Dependencies are used as they are

**Status:** accepted on 27 December 2026

**Problem:** Whether we may change the source code of FEBio, fTetWild, and the other tools.

**Options:** Change what we need; keep our own changed copies; use them as they are.

**Choice:** Use them as they are, at least at first.

| Rule | Meaning |
|---|---|
| Their source stays unchanged | Also not by a step in a build script |
| Build settings may differ | For example a compiler option, or which libraries are used |
| The owner is asked first | Before any change to a tool is tried, not after |
| We accept how a tool works | FEBio that behaves as its makers intended is good enough. We use its own features and settings |
| Each tool stays separate | It runs as its own program behind its adapter, and can be replaced |

**Reason:** Owner's decision. The platform must stay modular and pluggable. New versions of a tool
can be taken in without redoing our changes.

**Cost:** A fault in a tool must be avoided in our adapter, reported to its makers, or brought to the
owner.
