# 0008. Which solver does which mechanics

**Status:** accepted on 27 December 2026. Trials T3 to T5 still have to confirm it.

**Problem:** No tool found does tissue, whole-body motion, and multi-node contact.

**Options:** One solver for all; a solver for each job; our own.

**Choice:** FEBio for tissue and contact on one computer. Chrono for simplified whole-body motion. Kratos for structures and fluid-structure work without large contact. MOOSE tested first for contact across many computers.

**Reason:** FEBio has active muscle, tissue materials, contact, and rigid joints. It uses one computer per simulation. Kratos's contact documentation states no MPI support.

**Cost:** The same muscle model may need writing in more than one solver. If T5 fails, detailed whole-body contact needs our own solver or a smaller goal.
