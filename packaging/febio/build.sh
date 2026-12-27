#!/usr/bin/env bash
# Builds FEBio 4.13 (MIT), our solver for soft tissue and contact.
# Run with `pixi run -e tools febio`. The program lands in .tools/febio/bin.
set -euo pipefail
commit=32ae206ff4881dfb54f62296cd1558e58ed9fcc6
root=$(cd "$(dirname "$0")/../.." && pwd)
target="$root/.tools/febio"
[ "$(cat "$target/commit" 2>/dev/null)" = "$commit" ] && { echo "FEBio is already built"; exit 0; }
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
git clone -q --filter=blob:none https://github.com/febiosoftware/FEBio.git "$work/src"
git -C "$work/src" checkout -q "$commit"
options=(
  -DCMAKE_BUILD_TYPE=Release
  -DUSE_ZLIB=ON
  -DCMAKE_PREFIX_PATH="$CONDA_PREFIX"
  # FEBio uses std::find_if without including <algorithm>, which GCC 14 refuses.
  -DCMAKE_CXX_FLAGS="-include algorithm"
  # MKL gives FEBio its fast solver. It is not open source, but may be shared with a program.
  -DUSE_MKL=ON
  -DMKL_INC="$CONDA_PREFIX/include"
  -DMKL_LIB_DIR="$CONDA_PREFIX/lib"
  -DMKL_OMP_LIB="$CONDA_PREFIX/lib/libiomp5.so"
  -DCMAKE_EXE_LINKER_FLAGS=-fopenmp
)
cmake -S "$work/src" -B "$work/build" -G Ninja "${options[@]}"
cmake --build "$work/build" -j "${JOBS:-$(nproc)}"
mkdir -p "$target"
cp -r "$work/build/bin" "$work/build/lib" "$target/"
cp "$work"/src/LICENSE* "$target/" 2>/dev/null || true
echo "$commit" > "$target/commit"
