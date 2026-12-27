# 0015. GPU optional, CPU always supported

**Status:** accepted on 27 December 2026

**Problem:** Whether a GPU is needed to solve.

**Options:** CPU only; NVIDIA required; optional.

**Choice:** Every kind of study can run on a CPU. A GPU is used where a tool supports it.

**Reason:** FEBio, our main tissue solver, showed no GPU support. AMD and CPU-only clusters are common.

**Cost:** Some sound and rendering work is slow without a GPU.
