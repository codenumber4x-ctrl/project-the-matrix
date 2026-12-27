# 0025. A shape with holes stops a run

**Status:** accepted on 27 December 2026. Not built yet: today it only warns.

**Problem:** A mesher fills a shape with holes without complaint, and the result can look right and be
wrong.

**Options:** Warn; stop; stop unless the user allows it.

**Choice:** Stop unless the user allows it, in the study file or on the command line. An allowed hole
still gives a warning, and it is written into the results.

**Reason:** Owner's decision. A wrong result is worse than a stopped run.

**Cost:** Some parts of Z-Anatomy have small open edges, such as the humerus. They need repair, or a
clear yes from the user.
