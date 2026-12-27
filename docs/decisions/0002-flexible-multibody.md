# 0002. Flexible multibody FEA, no MuJoCo-style models

**Status:** accepted

**Problem:** What kind of mechanics is at the centre.

**Options:** Rigid links with ideal joints; flexible multibody FEA.

**Choice:** Flexible multibody FEA. A part may be simplified to rigid by the user.

**Reason:** The platform must give stress, deformation, and contact pressure over the body and through time.

**Cost:** Much slower than robot-training simulators.
