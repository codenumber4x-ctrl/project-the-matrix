# 0012. A project is an ordinary folder

**Status:** accepted on 27 December 2026

**Problem:** How work is stored.

**Options:** One binary file; a hidden managed folder; an open folder.

**Choice:** An open folder: YAML settings, OpenUSD scenes, original CAD, HDF5 results.

**Reason:** Works with Git, can be read without our software, and suits clusters when results are a few large files.

**Cost:** Users can break files by hand, so everything is checked on opening.
