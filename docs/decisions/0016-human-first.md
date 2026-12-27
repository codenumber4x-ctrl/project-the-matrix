# 0016. Human-like body and muscles first

**Status:** accepted

**Problem:** Which robot and actuators the first version is designed and tested on.

**Options:** Several kinds of robot at once; human-like body and muscles only.

**Choice:** Only a human-like body with human-like muscles for now. Motors, batteries,
hydraulic drives, and ROS support are left until later.

**Reason:** Owner's decision. Human muscle has many published measurements, so the solvers
can be checked against real data.

**Cost:** The platform is not shown to work for other robots until later. To keep that
possible, the core must not contain anything that only works for muscles.

## Later list

| Subject | Returns when |
|---|---|
| Electric motors | The human arm study is validated and the owner asks |
| Batteries and power | As above |
| Hydraulic drives | As above. Fluid flow itself stays in the plan |
| ROS and ROS 2 | A controller needs it |
| Robots without muscles | After the first release |
