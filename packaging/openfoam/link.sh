#!/usr/bin/env bash
# Puts OpenFOAM (GPL-3.0), our solver for flow and heat, where The Matrix looks for its tools. Pixi has already
# installed it, unchanged, from conda-forge. Run with `pixi run -e openfoam openfoam`.
set -euo pipefail
root=$(cd "$(dirname "$0")/../.." && pwd)
test -x "$CONDA_PREFIX/bin/blockMesh" || { echo "Run this with: pixi run -e openfoam openfoam" >&2; exit 1; }
mkdir -p "$root/.tools"
ln -sfn "$CONDA_PREFIX" "$root/.tools/openfoam"
echo "OpenFOAM is ready in .tools/openfoam"
